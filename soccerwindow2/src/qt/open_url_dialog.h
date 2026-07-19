// -*-c++-*-

/*!
  \file open_url_dialog.h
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

#ifndef SOCCERWINDOW2_QT_OPEN_URL_DIALOG_H
#define SOCCERWINDOW2_QT_OPEN_URL_DIALOG_H

#include <QDialog>
#include <QByteArray>
#include <QString>
#include <QUrl>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QNetworkAccessManager;
class QNetworkReply;
class QProgressBar;
class QPushButton;
class QShowEvent;

/*!
  \class OpenUrlDialog
  \brief Enter a direct game-log URL or browse log archives
         (archive.robocup.info and GitHub rcsoccersim/RoboCup2026).
 */
class OpenUrlDialog
    : public QDialog {

    Q_OBJECT

public:
    static const char * const DEFAULT_ARCHIVE_URL;
    static const char * const DEFAULT_ROBOCUP2026_URL;

    explicit OpenUrlDialog( QWidget * parent = nullptr );
    ~OpenUrlDialog();

    //! Prefill the URL field and navigate/download when the dialog is shown.
    void setInitialUrl( const QString & url );

    //! Resulting file display name after a successful download.
    QString displayName() const { return M_display_name; }

    //! Downloaded raw bytes (may be gzip-compressed or plain rcg).
    QByteArray content() const { return M_content; }

    //! Last URL that was successfully opened as a game log.
    QString openedUrl() const { return M_opened_url; }

private slots:
    void onGo();
    void onOpenSelected();
    void onItemActivated( QListWidgetItem * item );
    void onItemSelectionChanged();
    void onBrowseArchive();
    void onBrowseRoboCup2026();
    void onUp();
    void onReplyFinished( QNetworkReply * reply );
    void onDownloadProgress( qint64 received,
                             qint64 total );
    void onCancelDownload();

private:
    enum RequestKind {
        RequestNone,
        RequestListing,
        RequestFile
    };

    struct GitHubLocation {
        QString owner;
        QString repo;
        QString branch;
        QString path; // no leading slash
        bool valid = false;
    };

    void createWidgets();
    void showEvent( QShowEvent * event ) override;
    void setBusy( bool busy,
                  const QString & status = QString() );
    void navigateTo( const QUrl & url );
    void downloadFile( const QUrl & url );
    void cancelActiveReply();
    bool isGameLogUrl( const QUrl & url ) const;
    static bool isGameLogName( const QString & name );
    QUrl resolveHref( const QString & href ) const;
    void fillListingHtml( const QByteArray & html,
                          const QUrl & base_url );
    void fillListingGithubJson( const QByteArray & json,
                                const GitHubLocation & loc );
    void finishWithContent( const QUrl & url,
                            const QByteArray & data );
    QString fileNameFromUrl( const QUrl & url ) const;

    static GitHubLocation parseGitHubUrl( const QUrl & url );
    static QUrl githubTreeUrl( const GitHubLocation & loc );
    static QUrl githubApiContentsUrl( const GitHubLocation & loc );
    static QUrl githubRawUrl( const GitHubLocation & loc,
                              const QString & file_name = QString() );
    static QUrl toDownloadUrl( const QUrl & url );
    static bool looksLikeHtml( const QByteArray & data,
                               const QString & content_type );
    static bool looksLikeJson( const QByteArray & data,
                               const QString & content_type );

    QComboBox * M_url_edit;
    QPushButton * M_go_button;
    QPushButton * M_up_button;
    QPushButton * M_archive_button;
    QPushButton * M_robocup2026_button;
    QPushButton * M_open_button;
    QPushButton * M_cancel_button;
    QListWidget * M_list;
    QLabel * M_status_label;
    QProgressBar * M_progress;

    QNetworkAccessManager * M_nam;
    QNetworkReply * M_reply;
    RequestKind M_request_kind;
    QUrl M_request_url;
    QUrl M_current_dir;
    GitHubLocation M_github_loc;

    QString M_display_name;
    QByteArray M_content;
    QString M_opened_url;
    QString M_pending_initial_url;
};

#endif
