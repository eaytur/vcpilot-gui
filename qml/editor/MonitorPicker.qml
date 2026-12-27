import QtQuick

ChoiceBox {
    id: picker

    required property string monitor
    required property bool allowAll

    value: monitor
    choices: {
        const choices = Monitors.list.map(m => ({ value: m.id, text: m.name }));
        if (allowAll)
            choices.unshift({ value: "all", text: Monitors.nameOf("all") });
        // Keep the choice when that monitor is not connected now.
        if (!choices.some(choice => choice.value === monitor))
            choices.push({ value: monitor, text: Monitors.nameOf(monitor) });
        return choices;
    }
}
