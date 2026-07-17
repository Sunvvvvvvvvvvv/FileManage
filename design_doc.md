# FileManage Qt资源管理器 - 详细设计文档

## 1. 项目概述

### 1.1 项目名称
FileManage - Qt资源管理器

### 1.2 项目简介
基于 Qt6 框架开发的 Windows 资源管理器工具，支持多标签页浏览多个文件夹，提供图标视图、列表视图、详细信息三种显示模式，并实现完整的文件操作功能（复制、剪切、粘贴、删除、重命名、新建文件夹）。

### 1.3 技术栈
| 类别 | 技术 | 版本 |
|------|------|------|
| 语言 | C++ | C++17 |
| 框架 | Qt | 6.x |
| 构建工具 | CMake | 3.16+ |
| 操作系统 | Windows | Windows 10/11 |

### 1.4 目标用户
需要高效管理本地文件系统的 Windows 用户，特别是需要同时浏览多个文件夹的开发者和普通用户。

---

## 2. 架构设计

### 2.1 整体架构

```
┌─────────────────────────────────────────────────────────────┐
│                      MainWindow                            │
│  ┌──────────┐  ┌──────────┐  ┌─────────────────────────┐   │
│  │ MenuBar  │  │ ToolBar  │  │         StatusBar       │   │
│  └──────────┘  └──────────┘  └─────────────────────────┘   │
│                                                             │
│  ┌───────────────────────────────────────────────────────┐  │
│  │                    TabWidget                           │  │
│  │  ┌─────────────────┐  ┌─────────────────┐            │  │
│  │  │ FileBrowserWidget│  │ FileBrowserWidget│   ...     │  │
│  │  │ ┌─────────────┐ │  │ ┌─────────────┐ │            │  │
│  │  │ │   ToolBar   │ │  │ │   ToolBar   │ │            │  │
│  │  │ └─────────────┘ │  │ └─────────────┘ │            │  │
│  │  │ ┌─────────────┐ │  │ ┌─────────────┐ │            │  │
│  │  │ │ FileListView│ │  │ │ FileListView│ │            │  │
│  │  │ │             │ │  │ │             │ │            │  │
│  │  │ │  Icon/List/ │ │  │ │  Icon/List/ │ │            │  │
│  │  │ │   Detail    │ │  │ │   Detail    │ │            │  │
│  │  │ └─────────────┘ │  │ └─────────────┘ │            │  │
│  │  └─────────────────┘  └─────────────────┘            │  │
│  └───────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 模块划分

| 模块 | 类名 | 职责 | 所在文件 |
|------|------|------|----------|
| 主窗口 | MainWindow | 应用主窗口，管理菜单、工具栏、状态栏 | src/MainWindow.h/.cpp |
| 标签页 | TabWidget | 多标签页管理，支持新建/关闭/切换标签 | src/TabWidget.h/.cpp |
| 文件浏览器 | FileBrowserWidget | 单个文件夹浏览器，包含导航和视图 | src/FileBrowserWidget.h/.cpp |
| 文件列表视图 | FileListView | 三种视图模式（图标/列表/详细） | src/FileListView.h/.cpp |
| 地址栏 | PathEdit | 可编辑地址栏，带历史记录和自动补全 | src/PathEdit.h/.cpp |
| 文件操作 | FileOperationManager | 文件复制、剪切、粘贴、删除、重命名 | src/FileOperationManager.h/.cpp |
| 配置管理 | SettingsManager | 保存和恢复标签页配置 | src/SettingsManager.h/.cpp |

### 2.3 数据流

```
用户操作 → MainWindow/TabWidget → FileBrowserWidget → FileListView
                                                              ↓
                                                     QFileSystemModel
                                                              ↓
                                                      本地文件系统

文件操作请求 → MainWindow → FileOperationManager → QFile/QDir API → 本地文件系统
                                                              ↓
                                                     FileBrowserWidget.refresh()
```

---

## 3. 类设计

### 3.1 MainWindow

**类定义**：继承自 `QMainWindow`，作为应用主窗口。

**职责**：
- 创建并管理菜单栏、工具栏、状态栏
- 管理全局操作（复制、剪切、粘贴、删除、重命名、新建文件夹）
- 管理视图模式切换
- 协调 TabWidget 和 FileOperationManager

**成员变量**：

| 变量名 | 类型 | 说明 |
|--------|------|------|
| m_tabWidget | TabWidget* | 标签页容器 |
| m_fileOpManager | FileOperationManager* | 文件操作管理器 |
| m_actNewTab | QAction* | 新建标签页动作 |
| m_actCloseTab | QAction* | 关闭标签页动作 |
| m_actExit | QAction* | 退出动作 |
| m_actCopy | QAction* | 复制动作 |
| m_actPaste | QAction* | 粘贴动作 |
| m_actCut | QAction* | 剪切动作 |
| m_actDelete | QAction* | 删除动作 |
| m_actRename | QAction* | 重命名动作 |
| m_actNewFolder | QAction* | 新建文件夹动作 |
| m_viewGroup | QActionGroup* | 视图模式动作组 |
| m_actIconView | QAction* | 图标视图动作 |
| m_actListView | QAction* | 列表视图动作 |
| m_actDetailView | QAction* | 详细信息动作 |
| m_statusLabel | QLabel* | 状态栏信息标签 |

**公共方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| MainWindow | - | QWidget* parent | 构造函数 |

**保护方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| closeEvent | void | QCloseEvent* event | 窗口关闭事件处理，保存标签页配置 |

**私有方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| createActions | void | - | 创建所有菜单项和工具栏动作 |
| setupMenuBar | void | - | 设置菜单栏 |
| setupToolBar | void | - | 设置工具栏 |
| setupStatusBar | void | - | 设置状态栏 |
| updateActions | void | - | 根据当前选择状态更新动作可用性 |

**槽方法**：

| 方法名 | 参数 | 说明 |
|--------|------|------|
| onNewTab | - | 新建标签页 |
| onCloseTab | - | 关闭当前标签页 |
| onExit | - | 退出应用 |
| onViewModeTriggered | QAction* action | 切换视图模式 |
| onSelectionChanged | - | 选择变化时更新状态 |
| onCopy | - | 执行复制操作 |
| onPaste | - | 执行粘贴操作 |
| onCut | - | 执行剪切操作 |
| onDelete | - | 执行删除操作（带确认） |
| onRename | - | 执行重命名操作 |
| onNewFolder | - | 创建新文件夹 |
| onAbout | - | 显示关于对话框 |

---

### 3.2 TabWidget

**类定义**：继承自 `QTabWidget`，管理多个文件浏览器标签页。

**职责**：
- 创建和管理多个 FileBrowserWidget 实例
- 处理标签页的打开、关闭、切换
- 同步标签页标题与当前路径
- 支持标签锁定/解锁功能（锁定后不可关闭，标题显示🔒图标）
- 支持标签拖动移动位置（锁定状态和自定义标题跟随移动）
- 支持标签重命名（自定义标题，路径变化后保持不变）
- 标签栏右侧提供"+"按钮快速新建标签
- 标签右键菜单提供重命名、锁定/解锁选项

**成员变量**：

| 变量名 | 类型 | 说明 |
|--------|------|------|
| m_lockedTabs | QSet<int> | 被锁定的标签索引集合 |
| m_customTabTitles | QHash<int, QString> | 自定义标签标题映射 |
| m_contextTabIndex | int | 当前右键菜单对应的标签索引 |

**公共方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| TabWidget | - | QWidget* parent | 构造函数 |
| currentBrowser | FileBrowserWidget* | - | 获取当前活动的文件浏览器 |
| addNewTab | void | QString path = QString() | 新建标签页，默认打开当前路径或主页 |
| closeCurrentTab | void | - | 关闭当前标签页（锁定的标签不会被关闭） |
| allTabPaths | QStringList | - | 获取所有标签页的路径列表 |
| lockedTabIndices | QList<int> | - | 获取被锁定标签的索引列表 |
| restoreTabs | void | QStringList paths, int currentIndex, QList<int> lockedIndices | 恢复标签页状态（包含锁定状态） |

**保护方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| contextMenuEvent | void | QContextMenuEvent* event | 右键菜单事件（标签上显示锁定/解锁/关闭菜单） |
| mouseReleaseEvent | void | QMouseEvent* event | 鼠标释放事件（支持中键关闭未锁定标签） |

**私有方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| updateTabTitle | void | int index, QString path | 根据路径或自定义标题更新标签页标题和提示 |
| setTabLocked | void | int index, bool locked | 设置标签锁定状态 |
| isTabLocked | bool | int index | 判断标签是否被锁定 |
| setTabCustomTitle | void | int index, QString title | 设置标签自定义标题 |
| showContextMenu | void | QPoint pos, int tabIndex | 显示指定标签的右键菜单 |
| updateLockedTabIndices | void | int from, int to | 标签移动后同步锁定状态索引 |
| updateCustomTitleIndices | void | int from, int to | 标签移动后同步自定义标题索引 |
| removeIndexMappings | void | int removedIndex | 标签关闭后移除并整理锁定/标题索引 |

**槽方法**：

| 方法名 | 参数 | 说明 |
|--------|------|------|
| onNewTabTriggered | - | 响应新建标签页菜单动作 |
| onTabCloseRequested | int index | 关闭指定索引的标签页（忽略锁定的标签） |
| onCurrentChanged | int index | 切换到指定索引标签页 |
| onBrowserPathChanged | QString path | 浏览器路径变化时更新标签标题 |
| onLockTab | - | 锁定当前右键点击的标签 |
| onUnlockTab | - | 解锁当前右键点击的标签 |
| onRenameTab | - | 重命名当前右键点击的标签 |
| onTabMoved | int from, int to | 标签被拖动移动时同步锁定状态索引 |

---

### 3.3 FileBrowserWidget

**类定义**：继承自 `QWidget`，单个文件夹浏览器控件。

**职责**：
- 管理导航工具栏（后退、前进、向上、刷新）
- 管理地址栏（PathEdit）
- 管理文件列表视图（FileListView）
- 维护浏览历史
- 处理上下文菜单

**成员变量**：

| 变量名 | 类型 | 说明 |
|--------|------|------|
| m_toolBar | QToolBar* | 导航工具栏 |
| m_pathEdit | PathEdit* | 地址栏 |
| m_fileList | FileListView* | 文件列表视图 |
| m_viewSelector | QComboBox* | 视图模式选择器 |
| m_history | QStringList | 浏览历史记录 |
| m_historyIndex | int | 当前历史位置索引 |
| m_navigating | bool | 是否正在导航中 |

**公共方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| FileBrowserWidget | - | QString path, QWidget* parent | 构造函数 |
| currentPath | QString | - | 获取当前路径 |
| setPath | void | QString path | 设置当前路径 |
| setViewMode | void | FileListView::ViewMode mode | 设置视图模式 |
| refresh | void | - | 刷新当前目录 |
| selectedFiles | QList<QFileInfo> | - | 获取选中的文件列表 |

**信号**：

| 信号名 | 参数 | 说明 |
|--------|------|------|
| pathChanged | QString path | 当前路径变化 |
| openNewTabRequested | QString path | 请求在新标签页打开路径 |

**私有方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| setupUi | void | - | 设置 UI 布局 |
| createToolBar | void | - | 创建工具栏 |

**槽方法**：

| 方法名 | 参数 | 说明 |
|--------|------|------|
| onPathActivated | QString path | 地址栏路径被激活 |
| onPathChanged | QString path | 路径变化 |
| onViewModeChanged | int index | 视图模式变化 |
| onContextMenuRequested | QPoint pos, QList<QFileInfo> files | 右键菜单请求 |
| navigateUp | - | 向上一级目录 |
| navigateBack | - | 返回上一历史记录 |
| navigateForward | - | 前进到下一历史记录 |

---

### 3.4 FileListView

**类定义**：继承自 `QWidget`，文件列表视图控件，支持三种显示模式。

**职责**：
- 使用 QFileSystemModel 管理文件系统数据
- 提供图标视图、列表视图、详细信息三种显示模式
- 处理文件选择、双击打开、右键菜单
- 支持文件排序
- 禁用双击触发重命名，双击仅用于导航（进入文件夹或打开文件）

**枚举类型**：

| 枚举名 | 枚举值 | 说明 |
|--------|--------|------|
| ViewMode | IconMode | 图标视图模式 |
| | ListMode | 列表视图模式 |
| | DetailMode | 详细信息模式 |

**成员变量**：

| 变量名 | 类型 | 说明 |
|--------|------|------|
| m_model | QFileSystemModel* | 文件系统模型 |
| m_stack | QStackedWidget* | 视图切换容器 |
| m_iconView | QListView* | 图标视图 |
| m_listView | QListView* | 列表视图 |
| m_detailView | QTreeView* | 详细信息视图 |
| m_currentMode | ViewMode | 当前视图模式 |
| m_currentPath | QString | 当前路径 |
| m_showHiddenFiles | bool | 是否显示隐藏文件 |

**公共方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| FileListView | - | QWidget* parent | 构造函数 |
| setRootPath | void | QString path | 设置根路径 |
| currentPath | QString | - | 获取当前路径 |
| setViewMode | void | ViewMode mode | 设置视图模式 |
| viewMode | ViewMode | - | 获取当前视图模式 |
| setShowHiddenFiles | void | bool show | 设置是否显示隐藏文件 |
| showHiddenFiles | bool | - | 获取是否显示隐藏文件 |
| selectedFiles | QList<QFileInfo> | - | 获取选中文件列表 |
| currentFile | QFileInfo | - | 获取当前文件 |
| selectPath | void | QString path | 选中指定路径 |

**信号**：

| 信号名 | 参数 | 说明 |
|--------|------|------|
| pathActivated | QString path | 路径被激活（双击） |
| pathChanged | QString path | 路径变化 |
| contextMenuRequested | QPoint pos, QList<QFileInfo> files | 右键菜单请求 |
| selectionChanged | - | 选择状态变化 |

**私有方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| setupViews | void | - | 初始化三种视图 |
| connectView | void | QAbstractItemView* view | 连接视图信号 |

**槽方法**：

| 方法名 | 参数 | 说明 |
|--------|------|------|
| onActivated | QModelIndex index | 双击激活文件/文件夹 |
| onClicked | QModelIndex index | 单击选中 |
| onCustomContextMenu | QPoint pos | 右键菜单 |
| onSelectionChanged | - | 选择变化 |

---

### 3.5 PathEdit

**类定义**：继承自 `QComboBox`，可编辑的地址栏控件。

**职责**：
- 显示和编辑当前路径
- 维护路径历史记录（最多20条）
- 提供文件系统自动补全功能

**成员变量**：

| 变量名 | 类型 | 说明 |
|--------|------|------|
| m_history | QStringList | 路径历史记录 |
| m_fsModel | QFileSystemModel* | 文件系统模型（用于自动补全） |
| m_completer | QCompleter* | 自动补全器 |

**公共方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| PathEdit | - | QWidget* parent | 构造函数 |
| currentPath | QString | - | 获取当前路径 |
| setPath | void | QString path | 设置路径并更新历史 |

**信号**：

| 信号名 | 参数 | 说明 |
|--------|------|------|
| pathActivated | QString path | 路径被激活 |

**私有方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| setupCompleter | void | - | 设置自动补全 |
| updateHistory | void | QString path | 更新历史记录 |

**槽方法**：

| 方法名 | 参数 | 说明 |
|--------|------|------|
| onActivated | int index | 选择历史记录中的路径 |
| onEditingFinished | - | 编辑完成，验证并激活路径 |

---

### 3.6 FileOperationManager

**类定义**：继承自 `QObject`，文件操作管理器。

**职责**：
- 管理剪贴板（复制/剪切的文件列表）
- 执行文件复制、剪切、粘贴操作
- 执行文件删除、重命名操作
- 创建新文件夹

**枚举类型**：

| 枚举名 | 枚举值 | 说明 |
|--------|--------|------|
| Operation | Copy | 复制操作 |
| | Cut | 剪切操作 |

**内部数据结构**：

```cpp
struct ClipboardData {
    QStringList paths;    // 待操作的文件路径列表
    Operation op;         // 操作类型（复制/剪切）
};
```

**成员变量**：

| 变量名 | 类型 | 说明 |
|--------|------|------|
| m_clipboard | ClipboardData | 剪贴板数据 |

**公共方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| FileOperationManager | - | QObject* parent | 构造函数 |
| copyFiles | void | QList<QFileInfo> files | 复制文件到剪贴板 |
| cutFiles | void | QList<QFileInfo> files | 剪切文件到剪贴板 |
| pasteFiles | bool | QString targetDir | 粘贴文件到目标目录 |
| deleteFiles | bool | QList<QFileInfo> files | 删除文件 |
| renameFile | bool | QFileInfo file, QString newName | 重命名文件 |
| createFolder | bool | QString parentDir, QString name | 创建新文件夹 |
| hasClipboardFiles | bool | - | 是否有剪贴板内容 |
| clipboardOperation | Operation | - | 获取剪贴板操作类型 |

**私有方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| performCopy | bool | QStringList paths, QString targetDir | 执行复制操作 |
| performMove | bool | QStringList paths, QString targetDir | 执行移动操作 |
| copyDirectory | bool | QString srcPath, QString dstPath | 递归复制目录 |
| removeDirectory | bool | QString dirPath | 递归删除目录 |

---

### 3.7 SettingsManager

**类定义**：单例类，管理应用程序配置的保存和恢复。

**职责**：
- 保存和恢复标签页状态（所有标签页路径和当前激活标签）
- 保存和恢复显示隐藏文件设置
- 使用 QSettings 存储配置到本地 INI 文件

**成员变量**：

| 变量名 | 类型 | 说明 |
|--------|------|------|
| m_settings | QSettings* | 配置存储对象 |

**公共方法**：

| 方法名 | 返回值 | 参数 | 说明 |
|--------|--------|------|------|
| instance | SettingsManager& | - | 获取单例实例 |
| saveTabs | void | QStringList paths, int currentIndex | 保存标签页配置 |
| loadTabs | QStringList | int& currentIndex | 加载标签页配置 |
| saveShowHiddenFiles | void | bool show | 保存显示隐藏文件设置 |
| loadShowHiddenFiles | bool | - | 加载显示隐藏文件设置 |
| saveLockedTabs | void | QList<int> lockedIndices | 保存被锁定标签的索引列表 |
| loadLockedTabs | QList<int> | - | 加载被锁定标签的索引列表 |
| configFilePath | QString | - | 获取配置文件路径 |

**配置文件位置**：
- Windows: `%APPDATA%/SunCode/FileManage.ini`

---

## 4. 功能设计

### 4.1 文件浏览功能

| 功能点 | 描述 | 实现方式 |
|--------|------|----------|
| 多标签页浏览 | 支持同时打开多个文件夹 | TabWidget 管理多个 FileBrowserWidget |
| 路径导航 | 支持后退、前进、向上一级 | FileBrowserWidget 维护历史记录 |
| 地址栏输入 | 支持直接输入路径跳转 | PathEdit 带自动补全 |
| 双击打开 | 双击文件夹进入，双击文件用系统默认程序打开；禁用双击触发重命名 | FileListView::onActivated，setEditTriggers(EditKeyPressed) |
| 视图切换 | 图标/列表/详细信息三种模式 | FileListView 使用 QStackedWidget |
| 会话恢复 | 程序启动时恢复上次关闭时的标签页状态 | SettingsManager 保存/加载标签页配置 |
| 显示隐藏文件 | 默认不显示，可通过视图菜单切换并保存设置 | SettingsManager::saveShowHiddenFiles/loadShowHiddenFiles |
| 标签锁定 | 右键锁定标签后不可关闭，标题显示🔒图标，锁定状态保存到配置文件 | TabWidget::setTabLocked/isTabLocked + SettingsManager |
| 标签重命名 | 右键重命名标签，自定义标题路径变化后保持不变 | TabWidget::setTabCustomTitle |
| 新建标签 | 标签栏右侧"+"按钮快速新建标签 | QToolButton 放在 TabWidget 右上角 |

### 4.2 文件操作功能

| 功能点 | 描述 | 快捷键 | 实现方式 |
|--------|------|--------|----------|
| 复制 | 复制选中的文件/文件夹 | Ctrl+C | FileOperationManager::copyFiles |
| 剪切 | 剪切选中的文件/文件夹 | Ctrl+X | FileOperationManager::cutFiles |
| 粘贴 | 将剪贴板内容粘贴到当前目录 | Ctrl+V | FileOperationManager::pasteFiles |
| 删除 | 删除选中的文件/文件夹（带确认） | Del | FileOperationManager::deleteFiles |
| 重命名 | 重命名单个文件/文件夹 | F2 | FileOperationManager::renameFile |
| 新建文件夹 | 在当前目录创建新文件夹 | Ctrl+Shift+N | FileOperationManager::createFolder |
| 打开方式 | 选择程序打开文件（仅对文件有效） | - | QProcess 调用 rundll32.exe |

### 4.3 用户界面

| 界面元素 | 描述 | 实现方式 |
|----------|------|----------|
| 菜单栏 | 文件、编辑、视图、帮助 | QMenuBar |
| 状态栏 | 显示当前状态和选中数量 | QStatusBar + QLabel |
| 右键菜单 | 打开、打开方式、复制、剪切、删除、重命名、新建文件夹 | QMenu |
| 视图菜单 | 图标视图、列表视图、详细信息、显示隐藏文件（可勾选） | QMenu + QAction |

---

## 5. 项目文件结构

```
FileManage/
├── CMakeLists.txt          # CMake 构建配置
├── design_doc.md           # 详细设计文档
└── src/
    ├── main.cpp            # 程序入口
    ├── MainWindow.h        # 主窗口头文件
    ├── MainWindow.cpp      # 主窗口实现
    ├── TabWidget.h         # 标签页控件头文件
    ├── TabWidget.cpp       # 标签页控件实现
    ├── FileBrowserWidget.h # 文件浏览器控件头文件
    ├── FileBrowserWidget.cpp # 文件浏览器控件实现
    ├── FileListView.h      # 文件列表视图头文件
    ├── FileListView.cpp    # 文件列表视图实现
    ├── PathEdit.h          # 地址栏控件头文件
    ├── PathEdit.cpp        # 地址栏控件实现
    ├── FileOperationManager.h # 文件操作管理器头文件
    ├── FileOperationManager.cpp # 文件操作管理器实现
    ├── SettingsManager.h   # 配置管理器头文件
    └── SettingsManager.cpp # 配置管理器实现
```

---

## 6. 构建与运行

### 6.1 构建要求

- Qt 6.x 开发环境（推荐 6.5+）
- CMake 3.16+
- 支持 C++17 的编译器（MSVC 2019+/MinGW 8+）

### 6.2 构建命令

```powershell
# 设置 Qt 路径（如果未在系统环境变量中）
$env:QT6_DIR="D:\Qt\6.6.3\msvc2022_64"

# 创建构建目录并生成 Makefile
cmake -B build -S .

# 编译（Release 模式）
cmake --build build --config Release

# 运行
.\build\Release\FileManage.exe
```

### 6.3 CMake 自动探测

CMakeLists.txt 会自动尝试以下路径查找 Qt：
- 环境变量 QT6_DIR 或 QT_DIR
- D:\Qt\6.x.x\msvc2022_64
- D:\Qt\6.x.x\msvc2019_64
- D:\Qt\6.x.x\mingw_64

---

## 7. 信号槽连接关系

### 7.1 MainWindow 连接

| 信号源 | 信号 | 接收者 | 槽 |
|--------|------|--------|-----|
| m_actNewTab | triggered() | MainWindow | onNewTab() |
| m_actCloseTab | triggered() | MainWindow | onCloseTab() |
| m_actExit | triggered() | MainWindow | onExit() |
| m_viewGroup | triggered(QAction*) | MainWindow | onViewModeTriggered() |
| m_actCopy | triggered() | MainWindow | onCopy() |
| m_actPaste | triggered() | MainWindow | onPaste() |
| m_actCut | triggered() | MainWindow | onCut() |
| m_actDelete | triggered() | MainWindow | onDelete() |
| m_actRename | triggered() | MainWindow | onRename() |
| m_actNewFolder | triggered() | MainWindow | onNewFolder() |
| m_tabWidget | currentChanged(int) | MainWindow | onSelectionChanged() |

### 7.2 TabWidget 连接

| 信号源 | 信号 | 接收者 | 槽 |
|--------|------|--------|-----|
| QTabWidget | tabCloseRequested(int) | TabWidget | onTabCloseRequested() |
| QTabWidget | currentChanged(int) | TabWidget | onCurrentChanged() |
| FileBrowserWidget | pathChanged(QString) | TabWidget | onBrowserPathChanged() |
| FileBrowserWidget | openNewTabRequested(QString) | TabWidget | addNewTab() |

### 7.3 FileBrowserWidget 连接

| 信号源 | 信号 | 接收者 | 槽 |
|--------|------|--------|-----|
| PathEdit | pathActivated(QString) | FileBrowserWidget | onPathActivated() |
| FileListView | pathChanged(QString) | FileBrowserWidget | onPathChanged() |
| FileListView | contextMenuRequested(QPoint, QList<QFileInfo>) | FileBrowserWidget | onContextMenuRequested() |
| QComboBox | currentIndexChanged(int) | FileBrowserWidget | onViewModeChanged() |

---

## 8. 文档与代码一致性

本设计文档基于实际代码生成，所有类、方法、变量的定义均与源码保持一致。后续代码修改应同步更新本文档，确保文档与实现的一致性。
