// -*-c++-*-

#ifndef SOCCERWINDOW2_QT_WASM_THEME_H
#define SOCCERWINDOW2_QT_WASM_THEME_H

#ifdef __EMSCRIPTEN__

#include <QApplication>
#include <QColor>
#include <QGuiApplication>
#include <QIcon>
#include <QImage>
#include <QMainWindow>
#include <QPalette>
#include <QPixmap>
#include <QSet>
#include <QString>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>

inline bool
wasmUsesDarkScheme()
{
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

inline QPixmap
adaptToolbarPixmapForScheme( const QPixmap & source )
{
    if ( ! wasmUsesDarkScheme() )
    {
        return source;
    }

    QImage image = source.toImage().convertToFormat( QImage::Format_ARGB32 );
    QSet< QRgb > opaque_colors;

    for ( int y = 0; y < image.height(); ++y )
    {
        for ( int x = 0; x < image.width(); ++x )
        {
            const QColor color = image.pixelColor( x, y );
            if ( color.alpha() > 32 )
            {
                opaque_colors.insert( color.rgba() );
            }
        }
    }

    if ( opaque_colors.size() > 3 )
    {
        return source;
    }

    for ( int y = 0; y < image.height(); ++y )
    {
        for ( int x = 0; x < image.width(); ++x )
        {
            QColor color = image.pixelColor( x, y );
            if ( color.alpha() <= 32 )
            {
                continue;
            }

            if ( color.lightness() < 140 )
            {
                color.setRgb( 240, 240, 240, color.alpha() );
                image.setPixelColor( x, y, color );
            }
        }
    }

    return QPixmap::fromImage( image );
}

inline QIcon
wasmToolbarIconFromXpm( const char * const * xpm )
{
    const QPixmap pixmap = adaptToolbarPixmapForScheme( QPixmap( xpm ) );
    QIcon icon;
    icon.addPixmap( pixmap, QIcon::Normal, QIcon::Off );
    icon.addPixmap( pixmap, QIcon::Active, QIcon::Off );
    icon.addPixmap( pixmap, QIcon::Disabled, QIcon::Off );
    return icon;
}

inline void
applyWasmPalette( QApplication & app )
{
    QIcon::setThemeName( QString() );
    QIcon::setThemeSearchPaths( QStringList() );

    if ( QStyle * style = QStyleFactory::create( QStringLiteral( "Fusion" ) ) )
    {
        app.setStyle( style );
    }

    QPalette pal;
    if ( wasmUsesDarkScheme() )
    {
        const QColor window( 43, 43, 43 );
        const QColor base( 30, 30, 30 );
        const QColor text( 240, 240, 240 );

        pal.setColor( QPalette::Window, window );
        pal.setColor( QPalette::WindowText, text );
        pal.setColor( QPalette::Base, base );
        pal.setColor( QPalette::AlternateBase, QColor( 45, 45, 45 ) );
        pal.setColor( QPalette::ToolTipBase, QColor( 50, 50, 50 ) );
        pal.setColor( QPalette::ToolTipText, text );
        pal.setColor( QPalette::Text, text );
        pal.setColor( QPalette::Button, window );
        pal.setColor( QPalette::ButtonText, text );
        pal.setColor( QPalette::BrightText, Qt::red );
        pal.setColor( QPalette::Link, QColor( 96, 160, 255 ) );
        pal.setColor( QPalette::Highlight, QColor( 38, 79, 120 ) );
        pal.setColor( QPalette::HighlightedText, Qt::white );
        pal.setColor( QPalette::Light, QColor( 80, 80, 80 ) );
        pal.setColor( QPalette::Midlight, QColor( 65, 65, 65 ) );
        pal.setColor( QPalette::Dark, QColor( 25, 25, 25 ) );
        pal.setColor( QPalette::Mid, QColor( 55, 55, 55 ) );
        pal.setColor( QPalette::Shadow, Qt::black );
    }
    else
    {
        const QColor window( 212, 208, 200 );
        const QColor button( 212, 208, 200 );

        pal.setColor( QPalette::Window, window );
        pal.setColor( QPalette::WindowText, Qt::black );
        pal.setColor( QPalette::Base, Qt::white );
        pal.setColor( QPalette::AlternateBase, QColor( 245, 245, 245 ) );
        pal.setColor( QPalette::ToolTipBase, QColor( 255, 255, 220 ) );
        pal.setColor( QPalette::ToolTipText, Qt::black );
        pal.setColor( QPalette::Text, Qt::black );
        pal.setColor( QPalette::Button, button );
        pal.setColor( QPalette::ButtonText, Qt::black );
        pal.setColor( QPalette::BrightText, Qt::red );
        pal.setColor( QPalette::Link, QColor( 0, 0, 255 ) );
        pal.setColor( QPalette::Highlight, QColor( 0, 0, 128 ) );
        pal.setColor( QPalette::HighlightedText, Qt::white );
        pal.setColor( QPalette::Light, QColor( 255, 255, 255 ) );
        pal.setColor( QPalette::Midlight, QColor( 227, 227, 227 ) );
        pal.setColor( QPalette::Dark, QColor( 128, 128, 128 ) );
        pal.setColor( QPalette::Mid, QColor( 160, 160, 160 ) );
        pal.setColor( QPalette::Shadow, Qt::black );
    }

    app.setPalette( pal );
}

inline QString
wasmChromeStyleSheet()
{
    const QPalette & pal = qApp->palette();
    const QString window_bg = pal.color( QPalette::Window ).name();
    const QString menu_bg = pal.color( QPalette::Base ).name();
    const QString text = pal.color( QPalette::WindowText ).name();
    const QString highlight = pal.color( QPalette::Highlight ).name();
    const QString highlight_text = pal.color( QPalette::HighlightedText ).name();
    const QString hover_border = pal.color( QPalette::Mid ).name();

    return QStringLiteral(
               "QMenuBar { background-color: %1; color: %2; }"
               "QMenuBar::item:selected { background: %3; color: %4; }"
               "QMenu { background-color: %5; color: %2; }"
               "QMenu::item:selected { background: %3; color: %4; }"
               "QToolBar { background-color: %1; border: none; spacing: 3px; }"
               "QToolButton { background-color: %1; color: %2; border: 1px solid transparent; padding: 2px; }"
               "QToolButton:hover { border: 1px solid %6; }"
               "QToolButton:pressed { border: 1px solid %2; }"
               "QStatusBar { background-color: %1; color: %2; }" )
        .arg( window_bg, text, highlight, highlight_text, menu_bg, hover_border );
}

inline void
applyWasmChromeStyle( QMainWindow * window )
{
    if ( ! window )
    {
        return;
    }

    window->setStyleSheet( wasmChromeStyleSheet() );
}

inline void
applyWasmTheme( QApplication & app,
                QMainWindow * window = nullptr )
{
    applyWasmPalette( app );
    applyWasmChromeStyle( window );
}

#endif

#endif