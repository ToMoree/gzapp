import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: root

    readonly property int libraryPage: 0
    readonly property int homePage: 1
    readonly property int minePage: 2
    readonly property int newPatternPage: 3
    readonly property int editorPage: 4
    readonly property int importPage: 5
    readonly property int projectPage: 6
    readonly property int recognitionPage: 7
    readonly property int detailPage: 8
    readonly property int sharePage: 9
    readonly property int historyPage: 10
    property int editorReturnPage: homePage
    property bool qaRouteApplied: false
    property bool detailEditBlocked: false

    width: 390
    height: 844
    minimumWidth: 320
    minimumHeight: 560
    visible: true
    title: qsTr("gzapp")
    color: AppTheme.canvas
    Material.theme: Material.Light
    Material.primary: AppTheme.primary
    Material.accent: AppTheme.primaryDark
    Material.foreground: AppTheme.textPrimary
    Material.background: AppTheme.canvas

    function refreshAndShow(page) {
        appController.homeViewModel.load()
        pageStack.currentIndex = page
    }
    function openProject() {
        if (appController.projectViewModel.load()) {
            appController.projectViewModel.resumeTiming()
            pageStack.currentIndex = root.projectPage
        }
    }
    function openDetail(patternId) {
        if (appController.homeViewModel.load()
                && appController.patternEditorViewModel.load(patternId)) {
            root.detailEditBlocked = appController.homeViewModel.patternHasProject(patternId)
            appController.completionHistoryViewModel.load(patternId)
            pageStack.currentIndex = root.detailPage
        }
    }
    function startProject(patternId) {
        if (appController.homeViewModel.startProject(patternId) && appController.projectViewModel.load())
            pageStack.currentIndex = root.projectPage
    }
    function handleSystemBack() {
        const page = pageStack.currentIndex
        if (page === root.homePage)
            return false
        if (page === root.libraryPage || page === root.minePage) {
            root.refreshAndShow(root.homePage)
        } else if (page === root.newPatternPage) {
            pageStack.currentIndex = root.editorReturnPage
        } else if (page === root.editorPage) {
            pageStack.currentIndex = root.editorReturnPage
        } else if (page === root.importPage || page === root.recognitionPage) {
            pageStack.currentIndex = root.newPatternPage
        } else if (page === root.projectPage) {
            appController.projectViewModel.pauseTiming()
            root.refreshAndShow(root.homePage)
        } else if (page === root.detailPage) {
            root.refreshAndShow(root.libraryPage)
        } else if (page === root.sharePage || page === root.historyPage) {
            pageStack.currentIndex = root.detailPage
        } else {
            root.refreshAndShow(root.homePage)
        }
        return true
    }
    function applyQaRoute() {
        if (qaRouteApplied || !appController.ready || appController.qaPage.length === 0)
            return
        qaRouteApplied = true
        const route = appController.qaPage
        const patternId = appController.qaPatternId
        if (route === "library") refreshAndShow(libraryPage)
        else if (route === "mine") pageStack.currentIndex = minePage
        else if (route === "new") pageStack.currentIndex = newPatternPage
        else if (route === "import") pageStack.currentIndex = importPage
        else if (route === "recognition") pageStack.currentIndex = recognitionPage
        else if (route === "making") openProject()
        else if (route === "editor") {
            if (patternId.length > 0) appController.patternEditorViewModel.load(patternId)
            else appController.patternEditorViewModel.createNew()
            pageStack.currentIndex = editorPage
        } else if (patternId.length > 0
                   && appController.homeViewModel.load()
                   && appController.patternEditorViewModel.load(patternId)) {
            root.detailEditBlocked = appController.homeViewModel.patternHasProject(patternId)
            appController.completionHistoryViewModel.load(patternId)
            if (route === "share") pageStack.currentIndex = sharePage
            else if (route === "history") pageStack.currentIndex = historyPage
            else pageStack.currentIndex = detailPage
        }
    }

    AppController { id: appController; objectName: "appController" }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        StackLayout {
            id: pageStack
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.homePage
            visible: appController.ready

            LibraryPage {
                viewModel: appController.homeViewModel
                onCreateRequested: { root.editorReturnPage=root.libraryPage; pageStack.currentIndex=root.newPatternPage }
                onDetailRequested: function(patternId) { root.openDetail(patternId) }
            }
            HomeDashboardPage {
                viewModel: appController.homeViewModel
                onCreateRequested: { root.editorReturnPage=root.homePage; pageStack.currentIndex=root.newPatternPage }
                onContinueActiveRequested: root.openProject()
                onContinueProjectRequested: function(projectId) {
                    if (appController.homeViewModel.continueProject(projectId) && appController.projectViewModel.load())
                        pageStack.currentIndex=root.projectPage
                }
            }
            MinePage { viewModel: appController.projectViewModel }
            NewPatternPage {
                onBackRequested: pageStack.currentIndex=root.editorReturnPage
                onPasteTextRequested: pageStack.currentIndex=root.importPage
                onImageRecognitionRequested: { appController.imageRecognitionViewModel.reset(); pageStack.currentIndex=root.recognitionPage }
                onStepByStepRequested: { appController.patternEditorViewModel.createNew(); pageStack.currentIndex=root.editorPage }
            }
            PatternEditorV2Page {
                viewModel: appController.patternEditorViewModel
                onBackRequested: pageStack.currentIndex=root.editorReturnPage
                onSaved: function(patternId) { appController.homeViewModel.load(); root.openDetail(patternId) }
                onSavedAndStart: function(patternId) { appController.homeViewModel.load(); root.startProject(patternId) }
            }
            TextImportPage {
                viewModel: appController.textImportViewModel
                onBackRequested: pageStack.currentIndex=root.newPatternPage
                onFormatChecked: pageStack.currentIndex=root.editorPage
            }
            MakingPage {
                viewModel: appController.projectViewModel
                onBackRequested: { appController.projectViewModel.pauseTiming(); root.refreshAndShow(root.homePage) }
                onProjectCompleted: root.refreshAndShow(root.libraryPage)
                onProjectAbandoned: root.refreshAndShow(root.homePage)
            }
            ImageRecognitionPage {
                viewModel: appController.imageRecognitionViewModel
                onBackRequested: pageStack.currentIndex=root.newPatternPage
                onTextAccepted: function(text) { appController.textImportViewModel.changeRawText(text); pageStack.currentIndex=root.importPage }
            }
            PatternDetailPage {
                viewModel: appController.patternEditorViewModel
                historyViewModel: appController.completionHistoryViewModel
                editBlocked: root.detailEditBlocked
                onBackRequested: root.refreshAndShow(root.libraryPage)
                onEditRequested: { root.editorReturnPage=root.detailPage; pageStack.currentIndex=root.editorPage }
                onStartRequested: function(patternId) {
                    if (appController.homeViewModel.patternHasProject(patternId)) {
                        if (appController.homeViewModel.continuePattern(patternId)) root.openProject()
                    } else root.startProject(patternId)
                }
                onShareRequested: pageStack.currentIndex=root.sharePage
                onHistoryRequested: {
                    appController.completionHistoryViewModel.load(appController.patternEditorViewModel.patternId)
                    pageStack.currentIndex=root.historyPage
                }
                onDeleteRequested: function(patternId) {
                    if (appController.homeViewModel.removePattern(patternId))
                        root.refreshAndShow(root.libraryPage)
                }
            }
            SharePage { viewModel: appController.patternEditorViewModel; appBridge: appController; onBackRequested: pageStack.currentIndex=root.detailPage }
            HistoryPage {
                patternName: appController.patternEditorViewModel.name
                viewModel: appController.completionHistoryViewModel
                onBackRequested: pageStack.currentIndex=root.detailPage
                onStartRequested: root.startProject(appController.patternEditorViewModel.patternId)
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 76
            visible: appController.ready && pageStack.currentIndex <= root.minePage
            color: Qt.rgba(1, 0.996, 0.98, 0.98)
            border.color: AppTheme.outline
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Math.max(18, (parent.width - 430) / 2)
                anchors.rightMargin: Math.max(18, (parent.width - 430) / 2)
                NavIconButton { Layout.fillWidth: true; text: qsTr("图解库"); iconSource: Qt.resolvedUrl("assets/icons/library.svg"); selected: pageStack.currentIndex===root.libraryPage; onClicked: root.refreshAndShow(root.libraryPage) }
                NavIconButton { Layout.fillWidth: true; text: qsTr("主页"); iconSource: Qt.resolvedUrl("assets/icons/home.svg"); selected: pageStack.currentIndex===root.homePage; onClicked: root.refreshAndShow(root.homePage) }
                NavIconButton { Layout.fillWidth: true; text: qsTr("我的"); iconSource: Qt.resolvedUrl("assets/icons/user.svg"); selected: pageStack.currentIndex===root.minePage; onClicked: pageStack.currentIndex=root.minePage }
            }
        }
    }

    Connections {
        target: appController
        function onReadyChanged() { root.applyQaRoute() }
    }
    Component.onCompleted: applyQaRoute()

    onClosing: function(close) {
        if (Qt.platform.os !== "android")
            return
        close.accepted = false
        if (!root.handleSystemBack() && !appController.backgroundApplication())
            close.accepted = true
    }

    Pane {
        anchors.fill: parent
        visible: !appController.ready
        padding: 28
        background: Rectangle { color: AppTheme.canvas }
        ColumnLayout { anchors.centerIn: parent; width: Math.min(parent.width-48,420); spacing: 16
            BusyIndicator { Layout.alignment: Qt.AlignHCenter; running: !appController.initializationComplete; visible: running }
            Label { Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; text: appController.statusText; wrapMode: Text.WordWrap; color: AppTheme.danger }
            PrimaryButton { Layout.alignment: Qt.AlignHCenter; text: qsTr("重试初始化"); visible: appController.initializationComplete; onClicked: appController.initialize() }
        }
    }
}
