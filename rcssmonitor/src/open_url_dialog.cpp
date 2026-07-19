// -*-c++-*-

/*!
  \file open_url_dialog.cpp
  \brief Dialog to open a game log from a URL or browse log archives.
*/

/*
 *Copyright:

 Copyright (C) Hidehisa AKIYAMA

 This code is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 3, or (at your option)
 any later version.

 *EndCopyright:
 */

/////////////////////////////////////////////////////////////////////

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include "open_url_dialog.h"

#include <QtGlobal>

#if (QT_VERSION >= QT_VERSION_CHECK(5, 0, 0))
#include <QtWidgets>
#else
#include <QtGui>
#endif

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSet>
#include <QTimer>
#include <QUrlQuery>

#include <algorithm>
#include <climits>

const char * const OpenUrlDialog::DEFAULT_ARCHIVE_URL
    = "https://archive.robocup.info/Soccer/Simulation/2D/";

const char * const OpenUrlDialog::DEFAULT_ROBOCUP2026_URL
    = "https://github.com/rcsoccersim/RoboCup2026/tree/main/logs";

namespace {

QString normalizeDirUrl( const QUrl & url )
{
    QUrl u = url;
    QString path = u.path();
    if ( ! path.endsWith( QLatin1Char( '/' ) ) )
    {
        path += QLatin1Char( '/' );
        u.setPath( path );
    }
    return u.toString();
}

bool isParentHref( const QString & href )
{
    return href == QLatin1String( ".." )
        || href == QLatin1String( "../" )
        || href.endsWith( QLatin1String( "/.." ) )
        || href.endsWith( QLatin1String( "/../" ) );
}

struct ListingEntry {
    QString name;
    QUrl url;
    bool is_dir;
};

void sortAndFillList( QListWidget * list,
                      QList< ListingEntry > dirs,
                      QList< ListingEntry > files )
{
    auto byName = []( const ListingEntry & a,
                      const ListingEntry & b )
        {
            return QString::localeAwareCompare( a.name, b.name ) < 0;
        };
    std::sort( dirs.begin(), dirs.end(), byName );
    std::sort( files.begin(), files.end(), byName );

    list->clear();
    for ( const ListingEntry & e : dirs )
    {
        QListWidgetItem * item = new QListWidgetItem(
            QStringLiteral( "📁 %1/" ).arg( e.name ), list );
        item->setData( Qt::UserRole, e.url );
        item->setData( Qt::UserRole + 1, true );
        item->setToolTip( e.url.toString() );
    }
    for ( const ListingEntry & e : files )
    {
        QListWidgetItem * item = new QListWidgetItem(
            QStringLiteral( "⚽ %1" ).arg( e.name ), list );
        item->setData( Qt::UserRole, e.url );
        item->setData( Qt::UserRole + 1, false );
        item->setToolTip( e.url.toString() );
    }
}

} // namespace

namespace {

void applyRedirectPolicy( QNetworkRequest & request )
{
#if (QT_VERSION >= QT_VERSION_CHECK(5, 9, 0))
    request.setAttribute( QNetworkRequest::RedirectPolicyAttribute,
                          QNetworkRequest::NoLessSafeRedirectPolicy );
#elif (QT_VERSION >= QT_VERSION_CHECK(5, 6, 0))
    request.setAttribute( QNetworkRequest::FollowRedirectsAttribute, true );
#else
    Q_UNUSED( request );
#endif
}

} // namespace

/*-------------------------------------------------------------------*/
/*!

 */
bool
OpenUrlDialog::looksLikeHtml( const QByteArray & data,
                              const QString & content_type )
{
    if ( content_type.contains( QLatin1String( "text/html" ), Qt::CaseInsensitive )
         || content_type.contains( QLatin1String( "application/xhtml" ), Qt::CaseInsensitive ) )
    {
        return true;
    }

    const QByteArray head = data.left( 256 ).trimmed().toLower();
    return head.startsWith( "<!doctype html" )
        || head.startsWith( "<html" )
        || head.contains( "<table" );
}

/*-------------------------------------------------------------------*/
/*!

 */
bool
OpenUrlDialog::looksLikeJson( const QByteArray & data,
                              const QString & content_type )
{
    if ( content_type.contains( QLatin1String( "json" ), Qt::CaseInsensitive ) )
    {
        return true;
    }
    const QByteArray head = data.trimmed().left( 1 );
    return head == "[" || head == "{";
}

/*-------------------------------------------------------------------*/
/*!

 */
OpenUrlDialog::GitHubLocation
OpenUrlDialog::parseGitHubUrl( const QUrl & url )
{
    GitHubLocation loc;
    const QString host = url.host().toLower();
    QStringList parts = url.path().split( QLatin1Char( '/' ),
#if (QT_VERSION >= QT_VERSION_CHECK(5, 14, 0))
                                          Qt::SkipEmptyParts
#else
                                          QString::SkipEmptyParts
#endif
        );

    if ( host == QLatin1String( "github.com" ) )
    {
        // /owner/repo[/tree|/blob]/branch[/path...]]
        if ( parts.size() < 2 )
        {
            return loc;
        }
        loc.owner = parts[0];
        loc.repo = parts[1];
        loc.branch = QStringLiteral( "main" );
        if ( parts.size() >= 4
             && ( parts[2] == QLatin1String( "tree" )
                  || parts[2] == QLatin1String( "blob" ) ) )
        {
            loc.branch = parts[3];
            if ( parts.size() > 4 )
            {
                loc.path = QStringList( parts.mid( 4 ) ).join( QLatin1Char( '/' ) );
            }
        }
        else if ( parts.size() == 2 )
        {
            // repo root
        }
        else
        {
            return loc;
        }
        loc.valid = true;
        return loc;
    }

    if ( host == QLatin1String( "raw.githubusercontent.com" ) )
    {
        // /owner/repo/branch/path...
        if ( parts.size() < 4 )
        {
            return loc;
        }
        loc.owner = parts[0];
        loc.repo = parts[1];
        loc.branch = parts[2];
        loc.path = QStringList( parts.mid( 3 ) ).join( QLatin1Char( '/' ) );
        loc.valid = true;
        return loc;
    }

    if ( host == QLatin1String( "api.github.com" ) )
    {
        // /repos/owner/repo/contents[/path...]
        if ( parts.size() >= 4
             && parts[0] == QLatin1String( "repos" )
             && parts[3] == QLatin1String( "contents" ) )
        {
            loc.owner = parts[1];
            loc.repo = parts[2];
            loc.branch = QStringLiteral( "main" );
            const QUrlQuery query( url );
            if ( query.hasQueryItem( QStringLiteral( "ref" ) ) )
            {
                loc.branch = query.queryItemValue( QStringLiteral( "ref" ) );
            }
            if ( parts.size() > 4 )
            {
                loc.path = QStringList( parts.mid( 4 ) ).join( QLatin1Char( '/' ) );
            }
            loc.valid = true;
        }
        return loc;
    }

    return loc;
}

/*-------------------------------------------------------------------*/
/*!

 */
QUrl
OpenUrlDialog::githubTreeUrl( const GitHubLocation & loc )
{
    if ( ! loc.valid )
    {
        return QUrl();
    }
    QString path = QStringLiteral( "/%1/%2/tree/%3" )
        .arg( loc.owner, loc.repo, loc.branch );
    if ( ! loc.path.isEmpty() )
    {
        path += QLatin1Char( '/' ) + loc.path;
    }
    QUrl u;
    u.setScheme( QStringLiteral( "https" ) );
    u.setHost( QStringLiteral( "github.com" ) );
    u.setPath( path );
    return u;
}

/*-------------------------------------------------------------------*/
/*!

 */
QUrl
OpenUrlDialog::githubApiContentsUrl( const GitHubLocation & loc )
{
    if ( ! loc.valid )
    {
        return QUrl();
    }
    QString path = QStringLiteral( "/repos/%1/%2/contents" )
        .arg( loc.owner, loc.repo );
    if ( ! loc.path.isEmpty() )
    {
        path += QLatin1Char( '/' ) + loc.path;
    }
    QUrl u;
    u.setScheme( QStringLiteral( "https" ) );
    u.setHost( QStringLiteral( "api.github.com" ) );
    u.setPath( path );
    QUrlQuery query;
    query.addQueryItem( QStringLiteral( "ref" ), loc.branch );
    u.setQuery( query );
    return u;
}

/*-------------------------------------------------------------------*/
/*!

 */
QUrl
OpenUrlDialog::githubRawUrl( const GitHubLocation & loc,
                             const QString & file_name )
{
    if ( ! loc.valid )
    {
        return QUrl();
    }
    QString path = QStringLiteral( "/%1/%2/%3" )
        .arg( loc.owner, loc.repo, loc.branch );
    QString rel = loc.path;
    if ( ! file_name.isEmpty() )
    {
        if ( ! rel.isEmpty() )
        {
            rel += QLatin1Char( '/' );
        }
        rel += file_name;
    }
    if ( ! rel.isEmpty() )
    {
        path += QLatin1Char( '/' ) + rel;
    }
    QUrl u;
    u.setScheme( QStringLiteral( "https" ) );
    u.setHost( QStringLiteral( "raw.githubusercontent.com" ) );
    u.setPath( path );
    return u;
}

/*-------------------------------------------------------------------*/
/*!

 */
QUrl
OpenUrlDialog::toDownloadUrl( const QUrl & url )
{
    const GitHubLocation loc = parseGitHubUrl( url );
    if ( ! loc.valid || loc.path.isEmpty() )
    {
        return url;
    }

    const QString host = url.host().toLower();
    if ( host == QLatin1String( "raw.githubusercontent.com" ) )
    {
        return url;
    }

    // github.com/.../blob/.../file.rcg.gz  or tree path ending in game log
    if ( host == QLatin1String( "github.com" ) )
    {
        const QStringList parts = url.path().split( QLatin1Char( '/' ),
#if (QT_VERSION >= QT_VERSION_CHECK(5, 14, 0))
                                                    Qt::SkipEmptyParts
#else
                                                    QString::SkipEmptyParts
#endif
            );
        if ( parts.size() >= 4 && parts[2] == QLatin1String( "blob" ) )
        {
            return githubRawUrl( loc );
        }
        if ( isGameLogName( parts.isEmpty() ? QString() : parts.last() ) )
        {
            return githubRawUrl( loc );
        }
    }

    return url;
}

/*-------------------------------------------------------------------*/
/*!

 */
OpenUrlDialog::OpenUrlDialog( QWidget * parent )
    : QDialog( parent ),
      M_url_edit( nullptr ),
      M_go_button( nullptr ),
      M_up_button( nullptr ),
      M_archive_button( nullptr ),
      M_robocup2026_button( nullptr ),
      M_open_button( nullptr ),
      M_cancel_button( nullptr ),
      M_list( nullptr ),
      M_status_label( nullptr ),
      M_progress( nullptr ),
      M_nam( new QNetworkAccessManager( this ) ),
      M_reply( nullptr ),
      M_request_kind( RequestNone ),
      M_pending_initial_url()
{
    setWindowTitle( tr( "Open game log from URL" ) );
#ifdef __EMSCRIPTEN__
    setWindowModality( Qt::NonModal );
    setModal( false );
#else
    setWindowModality( Qt::WindowModal );
    setModal( true );
#endif
    resize( 780, 500 );

    createWidgets();

    connect( M_nam, SIGNAL( finished( QNetworkReply * ) ),
             this, SLOT( onReplyFinished( QNetworkReply * ) ) );

    M_url_edit->setCurrentText( QString::fromLatin1( DEFAULT_ROBOCUP2026_URL ) );
    setBusy( false,
             tr( "Paste a .rcg / .rcg.gz link, or browse RoboCup 2026 / archive.robocup.info." ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::setInitialUrl( const QString & url )
{
    M_pending_initial_url = url.trimmed();
    if ( M_url_edit && ! M_pending_initial_url.isEmpty() )
    {
        M_url_edit->setCurrentText( M_pending_initial_url );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::showEvent( QShowEvent * event )
{
    QDialog::showEvent( event );
    if ( ! M_pending_initial_url.isEmpty() )
    {
        const QString url = M_pending_initial_url;
        M_pending_initial_url.clear();
        M_url_edit->setCurrentText( url );
        QTimer::singleShot( 0, this, SLOT( onGo() ) );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
OpenUrlDialog::~OpenUrlDialog()
{
    cancelActiveReply();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::createWidgets()
{
    QVBoxLayout * main_layout = new QVBoxLayout( this );

    QHBoxLayout * url_row = new QHBoxLayout();
    M_url_edit = new QComboBox( this );
    M_url_edit->setEditable( true );
    M_url_edit->setInsertPolicy( QComboBox::NoInsert );
    M_url_edit->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );
    M_url_edit->addItem( QString::fromLatin1( DEFAULT_ROBOCUP2026_URL ) );
    M_url_edit->addItem( QString::fromLatin1(
        "https://github.com/rcsoccersim/RoboCup2026/tree/main/logs/Finals" ) );
    M_url_edit->addItem( QString::fromLatin1( DEFAULT_ARCHIVE_URL ) );
    M_url_edit->addItem( QString::fromLatin1(
        "https://archive.robocup.info/Soccer/Simulation/2D/logs/" ) );
    M_url_edit->addItem( QString::fromLatin1(
        "https://archive.robocup.info/Soccer/Simulation/2D/logs/RoboCup/" ) );
    M_url_edit->lineEdit()->setPlaceholderText(
        tr( "https://…/match.rcg.gz or archive / GitHub directory URL" ) );
    connect( M_url_edit->lineEdit(), SIGNAL( returnPressed() ),
             this, SLOT( onGo() ) );

    M_go_button = new QPushButton( tr( "Go" ), this );
    connect( M_go_button, SIGNAL( clicked() ), this, SLOT( onGo() ) );

    M_up_button = new QPushButton( tr( "Up" ), this );
    M_up_button->setToolTip( tr( "Parent directory" ) );
    connect( M_up_button, SIGNAL( clicked() ), this, SLOT( onUp() ) );

    M_robocup2026_button = new QPushButton( tr( "RoboCup 2026" ), this );
    M_robocup2026_button->setToolTip(
        tr( "Browse https://github.com/rcsoccersim/RoboCup2026 logs" ) );
    connect( M_robocup2026_button, SIGNAL( clicked() ),
             this, SLOT( onBrowseRoboCup2026() ) );

    M_archive_button = new QPushButton( tr( "Archive" ), this );
    M_archive_button->setToolTip(
        tr( "Browse https://archive.robocup.info/Soccer/Simulation/2D/" ) );
    connect( M_archive_button, SIGNAL( clicked() ),
             this, SLOT( onBrowseArchive() ) );

    url_row->addWidget( M_url_edit, 1 );
    url_row->addWidget( M_go_button );
    url_row->addWidget( M_up_button );
    url_row->addWidget( M_robocup2026_button );
    url_row->addWidget( M_archive_button );
    main_layout->addLayout( url_row );

    M_list = new QListWidget( this );
    M_list->setAlternatingRowColors( true );
    M_list->setSelectionMode( QAbstractItemView::SingleSelection );
    connect( M_list, SIGNAL( itemActivated( QListWidgetItem * ) ),
             this, SLOT( onItemActivated( QListWidgetItem * ) ) );
    connect( M_list, SIGNAL( itemSelectionChanged() ),
             this, SLOT( onItemSelectionChanged() ) );
    main_layout->addWidget( M_list, 1 );

    M_progress = new QProgressBar( this );
    M_progress->setMinimum( 0 );
    M_progress->setMaximum( 0 );
    M_progress->setVisible( false );
    main_layout->addWidget( M_progress );

    M_status_label = new QLabel( this );
    M_status_label->setWordWrap( true );
    main_layout->addWidget( M_status_label );

    QHBoxLayout * button_row = new QHBoxLayout();
    button_row->addStretch( 1 );

    M_open_button = new QPushButton( tr( "Open" ), this );
    M_open_button->setDefault( true );
    M_open_button->setEnabled( false );
    connect( M_open_button, SIGNAL( clicked() ), this, SLOT( onOpenSelected() ) );

    M_cancel_button = new QPushButton( tr( "Cancel" ), this );
    connect( M_cancel_button, SIGNAL( clicked() ), this, SLOT( onCancelDownload() ) );

    button_row->addWidget( M_open_button );
    button_row->addWidget( M_cancel_button );
    main_layout->addLayout( button_row );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::setBusy( bool busy,
                        const QString & status )
{
    M_go_button->setEnabled( ! busy );
    M_up_button->setEnabled( ! busy && ( M_current_dir.isValid() || M_github_loc.valid ) );
    M_archive_button->setEnabled( ! busy );
    M_robocup2026_button->setEnabled( ! busy );
    M_url_edit->setEnabled( ! busy );
    M_list->setEnabled( ! busy );
    M_progress->setVisible( busy );
    if ( busy )
    {
        M_progress->setMaximum( 0 );
        M_progress->setValue( 0 );
        M_open_button->setEnabled( false );
        M_cancel_button->setText( tr( "Cancel download" ) );
    }
    else
    {
        M_cancel_button->setText( tr( "Cancel" ) );
        onItemSelectionChanged();
    }

    if ( ! status.isEmpty() )
    {
        M_status_label->setText( status );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::cancelActiveReply()
{
    if ( M_reply )
    {
        M_reply->disconnect( this );
        M_reply->abort();
        M_reply->deleteLater();
        M_reply = nullptr;
    }
    M_request_kind = RequestNone;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onCancelDownload()
{
    if ( M_reply )
    {
        cancelActiveReply();
        setBusy( false, tr( "Download cancelled." ) );
        return;
    }

    reject();
}

/*-------------------------------------------------------------------*/
/*!

 */
bool
OpenUrlDialog::isGameLogName( const QString & name )
{
    const QString lower = name.toLower();
    return lower.endsWith( QLatin1String( ".rcg" ) )
        || lower.endsWith( QLatin1String( ".rcg.gz" ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
bool
OpenUrlDialog::isGameLogUrl( const QUrl & url ) const
{
    return isGameLogName( fileNameFromUrl( url ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
QString
OpenUrlDialog::fileNameFromUrl( const QUrl & url ) const
{
    QString path = url.path();
    while ( path.endsWith( QLatin1Char( '/' ) ) && path.size() > 1 )
    {
        path.chop( 1 );
    }
    const int slash = path.lastIndexOf( QLatin1Char( '/' ) );
    if ( slash >= 0 )
    {
        return path.mid( slash + 1 );
    }
    return path;
}

/*-------------------------------------------------------------------*/
/*!

 */
QUrl
OpenUrlDialog::resolveHref( const QString & href ) const
{
    if ( href.isEmpty()
         || href.startsWith( QLatin1Char( '#' ) )
         || href.startsWith( QLatin1String( "javascript:" ), Qt::CaseInsensitive )
         || href.startsWith( QLatin1String( "mailto:" ), Qt::CaseInsensitive ) )
    {
        return QUrl();
    }

    const QUrl base = M_current_dir.isValid()
        ? M_current_dir
        : M_request_url;
    return base.resolved( QUrl( href ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onBrowseArchive()
{
    M_github_loc = GitHubLocation();
    M_url_edit->setCurrentText( QString::fromLatin1( DEFAULT_ARCHIVE_URL ) );
    navigateTo( QUrl( QString::fromLatin1( DEFAULT_ARCHIVE_URL ) ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onBrowseRoboCup2026()
{
    M_url_edit->setCurrentText( QString::fromLatin1( DEFAULT_ROBOCUP2026_URL ) );
    navigateTo( QUrl( QString::fromLatin1( DEFAULT_ROBOCUP2026_URL ) ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onUp()
{
    if ( M_github_loc.valid )
    {
        GitHubLocation parent = M_github_loc;
        if ( parent.path.isEmpty() )
        {
            setBusy( false, tr( "Already at repository root." ) );
            return;
        }
        const int slash = parent.path.lastIndexOf( QLatin1Char( '/' ) );
        if ( slash < 0 )
        {
            parent.path.clear();
        }
        else
        {
            parent.path = parent.path.left( slash );
        }
        navigateTo( githubTreeUrl( parent ) );
        return;
    }

    if ( ! M_current_dir.isValid() )
    {
        return;
    }

    QUrl parent = M_current_dir.resolved( QUrl( QStringLiteral( ".." ) ) );
    if ( ! parent.path().endsWith( QLatin1Char( '/' ) ) )
    {
        parent.setPath( parent.path() + QLatin1Char( '/' ) );
    }
    navigateTo( parent );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onGo()
{
    const QString text = M_url_edit->currentText().trimmed();
    if ( text.isEmpty() )
    {
        M_status_label->setText( tr( "Please enter a URL." ) );
        return;
    }

    QUrl url = QUrl::fromUserInput( text );
    if ( ! url.isValid()
         || ( url.scheme() != QLatin1String( "http" )
              && url.scheme() != QLatin1String( "https" ) ) )
    {
        M_status_label->setText( tr( "Only http and https URLs are supported." ) );
        return;
    }

    // GitHub blob → raw download if it looks like a game log.
    const GitHubLocation gh = parseGitHubUrl( url );
    if ( gh.valid && isGameLogName( fileNameFromUrl( url ) ) )
    {
        downloadFile( toDownloadUrl( url ) );
        return;
    }

    if ( isGameLogUrl( url ) )
    {
        downloadFile( toDownloadUrl( url ) );
        return;
    }

    // Treat bare paths without extension as directory listings (non-GitHub).
    if ( ! gh.valid
         && ! url.path().endsWith( QLatin1Char( '/' ) )
         && ! fileNameFromUrl( url ).contains( QLatin1Char( '.' ) ) )
    {
        url.setPath( url.path() + QLatin1Char( '/' ) );
    }

    navigateTo( url );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onOpenSelected()
{
    QListWidgetItem * item = M_list->currentItem();
    if ( ! item )
    {
        onGo();
        return;
    }
    onItemActivated( item );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onItemSelectionChanged()
{
    QListWidgetItem * item = M_list->currentItem();
    if ( ! item || M_reply )
    {
        M_open_button->setEnabled( false );
        return;
    }

    const bool is_dir = item->data( Qt::UserRole + 1 ).toBool();
    M_open_button->setEnabled( true );
    M_open_button->setText( is_dir ? tr( "Open folder" ) : tr( "Open" ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onItemActivated( QListWidgetItem * item )
{
    if ( ! item )
    {
        return;
    }

    const QUrl url = item->data( Qt::UserRole ).toUrl();
    const bool is_dir = item->data( Qt::UserRole + 1 ).toBool();
    if ( ! url.isValid() )
    {
        return;
    }

    if ( is_dir )
    {
        navigateTo( url );
    }
    else
    {
        downloadFile( url );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::navigateTo( const QUrl & url )
{
    cancelActiveReply();

    M_request_kind = RequestListing;

    const GitHubLocation gh = parseGitHubUrl( url );
    QUrl fetch_url = url;
    QUrl display_url = url;

    if ( gh.valid )
    {
        M_github_loc = gh;
        // If path points at a single game-log file, download instead.
        if ( ! gh.path.isEmpty() && isGameLogName( fileNameFromUrl( url ) ) )
        {
            downloadFile( toDownloadUrl( url ) );
            return;
        }
        display_url = githubTreeUrl( gh );
        fetch_url = githubApiContentsUrl( gh );
        M_current_dir = display_url;
    }
    else
    {
        M_github_loc = GitHubLocation();
        M_current_dir = url;
        if ( ! M_current_dir.path().endsWith( QLatin1Char( '/' ) ) )
        {
            M_current_dir.setPath( M_current_dir.path() + QLatin1Char( '/' ) );
        }
        display_url = M_current_dir;
        fetch_url = M_current_dir;
    }

    M_request_url = fetch_url;

    const QString shown = gh.valid
        ? display_url.toString()
        : normalizeDirUrl( display_url );
    M_url_edit->setCurrentText( shown );
    if ( M_url_edit->findText( shown ) < 0 )
    {
        M_url_edit->addItem( shown );
    }

    setBusy( true, tr( "Loading directory listing…" ) );

    QNetworkRequest request( fetch_url );
    ::applyRedirectPolicy( request );
    if ( gh.valid )
    {
        request.setRawHeader( "Accept", "application/vnd.github+json" );
        request.setRawHeader( "User-Agent", "rcss-log-player-open-url" );
        request.setRawHeader( "X-GitHub-Api-Version", "2022-11-28" );
    }
    else
    {
        request.setRawHeader( "Accept", "text/html,application/xhtml+xml,*/*;q=0.8" );
        request.setRawHeader( "User-Agent", "rcss-log-player-open-url" );
    }

    M_reply = M_nam->get( request );
    connect( M_reply, SIGNAL( downloadProgress( qint64, qint64 ) ),
             this, SLOT( onDownloadProgress( qint64, qint64 ) ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::downloadFile( const QUrl & url_in )
{
    cancelActiveReply();

    const QUrl url = toDownloadUrl( url_in );

    M_request_kind = RequestFile;
    M_request_url = url;

    const QString shown = url_in.toString();
    M_url_edit->setCurrentText( shown );
    if ( M_url_edit->findText( shown ) < 0 )
    {
        M_url_edit->addItem( shown );
    }

    setBusy( true, tr( "Downloading %1 …" ).arg( fileNameFromUrl( url ) ) );

    QNetworkRequest request( url );
    ::applyRedirectPolicy( request );
    request.setRawHeader( "Accept", "application/octet-stream,*/*;q=0.8" );
    request.setRawHeader( "Accept-Encoding", "identity" );
    request.setRawHeader( "User-Agent", "rcss-log-player-open-url" );

    M_reply = M_nam->get( request );
    connect( M_reply, SIGNAL( downloadProgress( qint64, qint64 ) ),
             this, SLOT( onDownloadProgress( qint64, qint64 ) ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onDownloadProgress( qint64 received,
                                   qint64 total )
{
    if ( total > 0 )
    {
        M_progress->setMaximum( static_cast< int >( qMin( total, qint64( INT_MAX ) ) ) );
        M_progress->setValue( static_cast< int >( qMin( received, qint64( INT_MAX ) ) ) );
        M_status_label->setText(
            tr( "Downloading… %1 / %2 KB" )
            .arg( received / 1024 )
            .arg( total / 1024 ) );
    }
    else
    {
        M_progress->setMaximum( 0 );
        M_status_label->setText(
            tr( "Downloading… %1 KB" ).arg( received / 1024 ) );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::onReplyFinished( QNetworkReply * reply )
{
    if ( reply != M_reply )
    {
        reply->deleteLater();
        return;
    }

    M_reply = nullptr;
    const RequestKind kind = M_request_kind;
    M_request_kind = RequestNone;
    const QUrl url = M_request_url;
    const GitHubLocation gh_snapshot = M_github_loc;

    reply->deleteLater();

    if ( reply->error() == QNetworkReply::OperationCanceledError )
    {
        setBusy( false, tr( "Download cancelled." ) );
        return;
    }

    if ( reply->error() != QNetworkReply::NoError )
    {
        setBusy( false,
                 tr( "Network error: %1" ).arg( reply->errorString() ) );
        return;
    }

    const int status = reply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
    if ( status >= 400 )
    {
        setBusy( false, tr( "HTTP error %1 for %2" ).arg( status ).arg( url.toString() ) );
        return;
    }

    const QByteArray data = reply->readAll();
    if ( data.isEmpty() )
    {
        setBusy( false, tr( "Empty response from %1" ).arg( url.toString() ) );
        return;
    }

    const QString content_type
        = reply->header( QNetworkRequest::ContentTypeHeader ).toString();

    if ( kind == RequestFile )
    {
        if ( looksLikeHtml( data, content_type ) )
        {
            M_current_dir = url;
            if ( ! M_current_dir.path().endsWith( QLatin1Char( '/' ) ) )
            {
                M_current_dir.setPath( M_current_dir.path() + QLatin1Char( '/' ) );
            }
            fillListingHtml( data, M_current_dir );
            setBusy( false,
                     tr( "Directory: %1  (%2 items)" )
                     .arg( M_current_dir.toString() )
                     .arg( M_list->count() ) );
            return;
        }

        // GitHub API sometimes returns a JSON blob object for a single file.
        if ( looksLikeJson( data, content_type ) )
        {
            const QJsonDocument doc = QJsonDocument::fromJson( data );
            if ( doc.isObject() )
            {
                const QJsonObject obj = doc.object();
                if ( obj.value( QStringLiteral( "type" ) ).toString()
                     == QLatin1String( "file" ) )
                {
                    const QString download = obj.value( QStringLiteral( "download_url" ) ).toString();
                    if ( ! download.isEmpty() )
                    {
                        downloadFile( QUrl( download ) );
                        return;
                    }
                }
            }
        }

        finishWithContent( url, data );
        return;
    }

    // Listing request
    if ( looksLikeJson( data, content_type ) )
    {
        fillListingGithubJson( data, gh_snapshot.valid ? gh_snapshot : parseGitHubUrl( url ) );
        setBusy( false,
                 tr( "Directory: %1  (%2 items — folders and .rcg logs)" )
                 .arg( githubTreeUrl( M_github_loc ).toString() )
                 .arg( M_list->count() ) );
        return;
    }

    if ( ! looksLikeHtml( data, content_type )
         && isGameLogUrl( url ) )
    {
        finishWithContent( url, data );
        return;
    }

    fillListingHtml( data, M_current_dir.isValid() ? M_current_dir : url );
    setBusy( false,
             tr( "Directory: %1  (%2 items — folders and .rcg logs)" )
             .arg( ( M_current_dir.isValid() ? M_current_dir : url ).toString() )
             .arg( M_list->count() ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::finishWithContent( const QUrl & url,
                                  const QByteArray & data )
{
    M_display_name = fileNameFromUrl( url );
    if ( M_display_name.isEmpty() )
    {
        M_display_name = QStringLiteral( "download.rcg" );
    }
    M_content = data;
    M_opened_url = url.toString();

    setBusy( false, tr( "Downloaded %1 (%2 KB)" )
             .arg( M_display_name )
             .arg( data.size() / 1024 ) );
    accept();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::fillListingGithubJson( const QByteArray & json,
                                      const GitHubLocation & loc_in )
{
    GitHubLocation loc = loc_in;
    if ( ! loc.valid )
    {
        loc = M_github_loc;
    }

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson( json, & err );
    if ( err.error != QJsonParseError::NoError )
    {
        M_list->clear();
        M_status_label->setText( tr( "Failed to parse GitHub listing: %1" ).arg( err.errorString() ) );
        return;
    }

    // Single file object.
    if ( doc.isObject() )
    {
        const QJsonObject obj = doc.object();
        if ( obj.value( QStringLiteral( "type" ) ).toString() == QLatin1String( "file" ) )
        {
            const QString name = obj.value( QStringLiteral( "name" ) ).toString();
            const QString download = obj.value( QStringLiteral( "download_url" ) ).toString();
            if ( isGameLogName( name ) && ! download.isEmpty() )
            {
                downloadFile( QUrl( download ) );
                return;
            }
        }
        M_list->clear();
        M_status_label->setText( tr( "GitHub path is not a directory of game logs." ) );
        return;
    }

    if ( ! doc.isArray() )
    {
        M_list->clear();
        M_status_label->setText( tr( "Unexpected GitHub API response." ) );
        return;
    }

    M_github_loc = loc;
    M_current_dir = githubTreeUrl( loc );

    QList< ListingEntry > dirs;
    QList< ListingEntry > files;

    const QJsonArray arr = doc.array();
    for ( const QJsonValue & v : arr )
    {
        if ( ! v.isObject() )
        {
            continue;
        }
        const QJsonObject obj = v.toObject();
        const QString name = obj.value( QStringLiteral( "name" ) ).toString();
        const QString type = obj.value( QStringLiteral( "type" ) ).toString();
        if ( name.isEmpty() )
        {
            continue;
        }

        if ( type == QLatin1String( "dir" ) )
        {
            GitHubLocation child = loc;
            if ( child.path.isEmpty() )
            {
                child.path = name;
            }
            else
            {
                child.path += QLatin1Char( '/' ) + name;
            }
            ListingEntry e;
            e.name = name;
            e.url = githubTreeUrl( child );
            e.is_dir = true;
            dirs.append( e );
        }
        else if ( type == QLatin1String( "file" ) && isGameLogName( name ) )
        {
            ListingEntry e;
            e.name = name;
            e.is_dir = false;
            const QString download = obj.value( QStringLiteral( "download_url" ) ).toString();
            if ( ! download.isEmpty() )
            {
                e.url = QUrl( download );
            }
            else
            {
                e.url = githubRawUrl( loc, name );
            }
            files.append( e );
        }
    }

    sortAndFillList( M_list, dirs, files );
    M_url_edit->setCurrentText( M_current_dir.toString() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
OpenUrlDialog::fillListingHtml( const QByteArray & html,
                                const QUrl & base_url )
{
    M_github_loc = GitHubLocation();
    M_current_dir = base_url;
    if ( ! M_current_dir.path().endsWith( QLatin1Char( '/' ) ) )
    {
        M_current_dir.setPath( M_current_dir.path() + QLatin1Char( '/' ) );
    }

    const QString text = QString::fromUtf8( html );

#if (QT_VERSION >= QT_VERSION_CHECK(5, 0, 0))
    QRegularExpression re( QStringLiteral( R"re(<a\s+[^>]*href\s*=\s*["']([^"']+)["'][^>]*>)re" ),
                           QRegularExpression::CaseInsensitiveOption );
    QRegularExpressionMatchIterator it = re.globalMatch( text );
#else
    QRegExp re( QStringLiteral( "<a\\s+[^>]*href\\s*=\\s*[\"']([^\"']+)[\"'][^>]*>" ),
                Qt::CaseInsensitive );
#endif

    QList< ListingEntry > dirs;
    QList< ListingEntry > files;
    QSet< QString > seen;

#if (QT_VERSION >= QT_VERSION_CHECK(5, 0, 0))
    while ( it.hasNext() )
    {
        const QRegularExpressionMatch match = it.next();
        const QString href = match.captured( 1 ).trimmed();
#else
    int pos = 0;
    while ( ( pos = re.indexIn( text, pos ) ) != -1 )
    {
        const QString href = re.cap( 1 ).trimmed();
        pos += re.matchedLength();
#endif

        if ( href.isEmpty()
             || href.startsWith( QLatin1Char( '?' ) )
             || href.startsWith( QLatin1Char( '#' ) )
             || href.contains( QLatin1String( "_h5ai" ) )
             || href.contains( QLatin1String( "larsjung.de" ) ) )
        {
            continue;
        }

        if ( isParentHref( href ) )
        {
            continue;
        }

        QUrl item_url = M_current_dir.resolved( QUrl( href ) );
        if ( ! item_url.isValid() )
        {
            continue;
        }
        if ( ! base_url.host().isEmpty()
             && item_url.host() != base_url.host() )
        {
            continue;
        }

        QString name = fileNameFromUrl( item_url );
        if ( name.isEmpty() || name == QLatin1String( "." ) )
        {
            continue;
        }

        const bool is_dir = href.endsWith( QLatin1Char( '/' ) )
            || item_url.path().endsWith( QLatin1Char( '/' ) );

        if ( ! is_dir && ! isGameLogName( name ) )
        {
            continue;
        }

        if ( is_dir && ! item_url.path().endsWith( QLatin1Char( '/' ) ) )
        {
            item_url.setPath( item_url.path() + QLatin1Char( '/' ) );
        }

        const QString key = item_url.toString();
        if ( seen.contains( key ) )
        {
            continue;
        }
        seen.insert( key );

        ListingEntry entry;
        entry.name = name;
        entry.url = item_url;
        entry.is_dir = is_dir;
        if ( is_dir )
        {
            dirs.append( entry );
        }
        else
        {
            files.append( entry );
        }
    }

    sortAndFillList( M_list, dirs, files );
    M_url_edit->setCurrentText( normalizeDirUrl( M_current_dir ) );
}
