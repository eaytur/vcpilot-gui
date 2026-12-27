#pragma once

#include <QJsonObject>
#include <QList>
#include <QPoint>
#include <QRect>
#include <QString>

/// Where a widget is on the desktop. It is stored as the distance to the
/// nearest corner of its screen, so a widget in the lower right corner stays
/// there when the resolution, the scaling or the taskbar changes.
struct Place {
    QString screen;
    bool right = false;
    bool bottom = false;
    int x = 0;  ///< Distance to the left or right edge.
    int y = 0;  ///< Distance to the top or bottom edge.

    bool operator==(const Place&) const = default;
};

QJsonObject toJson(const Place& place);
Place placeFromJson(const QJsonObject& json);

/// The area is the part of the screen without the taskbar.
Place placeOf(const QRect& window, const QRect& area, const QString& screen);
/// Always inside the area, also when the area became smaller.
QPoint positionFor(const Place& place, const QSize& window, const QRect& area);

/// Moves a dragged window onto a nearby screen edge or neighbour.
QPoint snapped(const QRect& window, const QRect& area, const QList<QRect>& others);

/// A free spot for a new widget, from the upper right corner downwards.
QPoint freeSpot(const QSize& window, const QRect& area, const QList<QRect>& others);
