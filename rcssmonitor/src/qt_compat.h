// -*-c++-*-

#ifndef RCSSMONITOR_QT_COMPAT_H
#define RCSSMONITOR_QT_COMPAT_H

#include <QIcon>
#include <QKeySequence>
#include <QLayout>
#include <QPixmap>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QKeyCombination>
#endif

#ifdef __EMSCRIPTEN__
#include "qt_wasm_theme.h"
#endif

inline QKeySequence
makeKeySequence( const int mod1,
                 const int mod2,
                 const Qt::Key key )
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const auto modifiers = Qt::KeyboardModifiers(
        static_cast<Qt::KeyboardModifier>( mod1 )
        | static_cast<Qt::KeyboardModifier>( mod2 ) );
    return QKeySequence( QKeyCombination( modifiers, key ) );
#else
    return QKeySequence( mod1 + mod2 + key );
#endif
}

inline void
setLayoutMargin( QLayout * layout,
                 const int margin )
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    layout->setContentsMargins( margin, margin, margin, margin );
#else
    layout->setMargin( margin );
#endif
}

inline QIcon
toolbarIconFromXpm( const char * const * xpm )
{
#ifdef __EMSCRIPTEN__
    return wasmToolbarIconFromXpm( xpm );
#else
    const QPixmap pixmap( xpm );
    QIcon icon;
    icon.addPixmap( pixmap, QIcon::Normal, QIcon::Off );
    icon.addPixmap( pixmap, QIcon::Active, QIcon::Off );
    icon.addPixmap( pixmap, QIcon::Disabled, QIcon::Off );
    return icon;
#endif
}

#endif