import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: root

    readonly property int homePage: 0
    readonly property int newPatternPage: 1
    readonly property int editorPage: 2
    readonly property int importPage: 3
    readonly property int projectPage: 4
    readonly property int imageRecognitionPage: 5

    width: 420
    height: 760
    minimumWidth: 320
    minimumHeight: 520
    visible: true
    title: qsTr("钩织进度")
    color: AppTheme.canvas
    Material.theme: Material.Light
    Material.primary: AppTheme.primary
    Material.accent: AppTheme.primary
    Material.foreground: AppTheme.textPrimary
    Material.background: AppTheme.canvas

    function returnHome() {
        appController.homeViewModel.load();
        pageStack.currentIndex = root.homePage;
    }

    AppController {
        id: appController
        objectName: "appController"
    }

    StackLayout {
        id: pageStack

        anchors.fill: parent
        currentIndex: root.homePage
        visible: appController.ready

        HomePage {
            viewModel: appController.homeViewModel

            onCreateRequested: pageStack.currentIndex = root.newPatternPage
            onEditRequested: patternId => {
                if (appController.patternEditorViewModel.load(patternId))
                    pageStack.currentIndex = root.editorPage;
            }
            onContinueRequested: {
                if (appController.projectViewModel.load())
                    pageStack.currentIndex = root.projectPage;
            }
            onStartRequested: patternId => {
                if (appController.homeViewModel.startProject(patternId) && appController.projectViewModel.load()) {
                    pageStack.currentIndex = root.projectPage;
                }
            }
        }

        NewPatternPage {
            onBackRequested: pageStack.currentIndex = root.homePage
            onPasteTextRequested: pageStack.currentIndex = root.importPage
            onImageRecognitionRequested: {
                appController.imageRecognitionViewModel.reset();
                pageStack.currentIndex = root.imageRecognitionPage;
            }
            onStepByStepRequested: {
                appController.patternEditorViewModel.createNew();
                pageStack.currentIndex = root.editorPage;
            }
        }

        PatternEditorPage {
            viewModel: appController.patternEditorViewModel
            onBackRequested: root.returnHome()
            onSaved: root.returnHome()
        }

        TextImportPage {
            viewModel: appController.textImportViewModel
            onBackRequested: pageStack.currentIndex = root.newPatternPage
            onFormatChecked: pageStack.currentIndex = root.editorPage
        }

        ProjectPage {
            viewModel: appController.projectViewModel
            onBackRequested: root.returnHome()
            onProjectEnded: root.returnHome()
        }

        ImageRecognitionPage {
            viewModel: appController.imageRecognitionViewModel
            onBackRequested: pageStack.currentIndex = root.newPatternPage
            onTextAccepted: text => {
                appController.textImportViewModel.changeRawText(text);
                pageStack.currentIndex = root.importPage;
            }
        }
    }

    Pane {
        anchors.fill: parent
        visible: !appController.ready
        padding: AppTheme.spaceXLarge

        background: Rectangle {
            color: AppTheme.canvas
        }

        ColumnLayout {
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 420)
            spacing: 16

            BusyIndicator {
                Layout.alignment: Qt.AlignHCenter
                running: !appController.initializationComplete
                visible: running
            }

            Label {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: appController.statusText
                wrapMode: Text.WordWrap
                color: "#a23b32"
            }

            PrimaryButton {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("重试初始化")
                visible: appController.initializationComplete
                onClicked: appController.initialize()
            }
        }
    }

    Connections {
        target: appController.homeViewModel

        function onRouteChanged() {
            if (appController.homeViewModel.route === 1)
                pageStack.currentIndex = root.projectPage;
        }
    }

    Component.onCompleted: {
        if (appController.ready && appController.homeViewModel.hasActiveProject)
            pageStack.currentIndex = root.projectPage;
    }
}
