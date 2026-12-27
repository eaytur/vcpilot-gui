pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

IconButton {
    id: picker

    signal chosen(name: string)

    label: qsTr("Choose an icon")
    onClicked: popup.open()

    Popup {
        id: popup
        y: picker.height + 4
        padding: 8

        Grid {
            columns: 6

            Repeater {
                model: ["desktop", "laptop", "gamepad", "tv", "stream", "work", "monitor", "film", "sun", "sunset", "moon", "star"]

                IconButton {
                    required property string modelData

                    iconName: modelData
                    label: modelData
                    onClicked: {
                        popup.close();
                        picker.iconName = modelData;
                        picker.chosen(modelData);
                    }
                }
            }
        }
    }
}
