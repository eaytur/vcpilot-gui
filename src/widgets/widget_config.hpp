#pragma once

#include <QJsonObject>
#include <QString>

// A widget is stored as JSON:
//
//   id, name, visible, locked, onTop
//   look:   { color, theme: auto|light|dark, size: small|medium|large,
//             opacity: 40..100, showTitle }
//   blocks: what the widget contains, from top to bottom
//     { type: "slider",  monitor, setting: brightness|contrast|volume }
//     { type: "inputs",  monitor, items: [{ name, icon, value }] }
//     { type: "presets", monitor, items: [{ name, icon, brightness?, contrast?, volume? }] }
//   place:  where it is on the desktop, see placement.hpp
//
// "monitor" is a monitor ID or "all".

/// Makes any JSON object a valid widget: fills in what is missing and drops
/// what makes no sense, because the user may have edited the file.
QJsonObject normalizeWidget(const QJsonObject& widget);

/// A new widget. The template is "inputs", "sliders", "presets" or "empty".
/// currentInput is what the monitor shows now, or -1.
QJsonObject widgetFromTemplate(const QString& name, const QString& monitor, int currentInput);
