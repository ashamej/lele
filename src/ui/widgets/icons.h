#pragma once

#include <QColor>
#include <QIcon>
#include <QPixmap>

enum class AppIcon {
    Play,
    Pause,
    Prev,
    Next,
    Heart,
    HeartFilled,
    Search,
    Sun,
    Moon,
    Library,
    Discover,
    Clock,
    Plus,
    Folder,
    File,
    Refresh,
    List,
    Grid,
    Queue,
    Lyrics,
    Volume,
    Mute,
    Repeat,
    RepeatOne,
    Shuffle,
    ChevronLeft,
    ChevronRight,
    ChevronDown,
    Key,
    Trash,
    Edit,
    Close,
    ArrowUp,
    ArrowDown,
    Sparkle
};

namespace Icons {
QPixmap pixmap(AppIcon icon, const QColor &color, int size = 20, qreal dpr = 2.0);
QIcon icon(AppIcon icon, const QColor &color, int size = 20);
} // namespace Icons
