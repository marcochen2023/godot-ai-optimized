# AI 優化版 Godot 引擎

<p align="center">
  <a href="https://godotengine.org">
    <img src="logo_outlined.svg" width="400" alt="Godot Engine logo">
  </a>
</p>

<p align="center">
  <a href="README.md">English</a> | <strong>繁體中文</strong>
</p>

## 概述

這是 [Godot Engine](https://godotengine.org) 的分支版本，內建 **AI 開發工具**，透過 [Model Context Protocol (MCP)](https://modelcontextprotocol.io/) 實現。無需安裝插件或額外設定，即可在編輯器中直接使用 AI 輔助遊戲開發。

使用此分支，你可以透過 **Claude Code**（或任何相容 MCP 的 AI 客戶端）來：
- 用自然語言描述直接生成完整遊戲專案
- 自動建立場景、撰寫腳本、設定輸入映射
- 一鍵指令自動除錯與修復錯誤
- 生成視覺小說 / AVG / Galgame 劇情資料
- 匯入並管理背景音樂，自動生成控制器腳本

## 主要功能

### 原生 MCP 伺服器（C++ 模組）

高效能 MCP 伺服器以 C++ 模組形式直接內建於引擎中（`modules/mcp_server/`）。編輯器啟動時自動運行 — 零設定即可使用。

- **傳輸方式**：WebSocket（連接埠 6550）或 stdio
- **協定**：JSON-RPC 2.0，完整支援 MCP 規範
- **36 個 MCP 工具**，涵蓋 7 大類別
- **12 個 MCP 資源**，用於專案/編輯器內省
- **3 個 MCP 提示詞**，引導式工作流程

### MCP 工具一覽（共 36 個）

| 類別 | 工具 |
|------|------|
| **場景** | `get_scene_tree`, `create_node`, `delete_node`, `modify_node`, `save_scene`, `load_scene`, `build_scene`, `connect_signal` |
| **腳本** | `create_script`, `edit_script`, `validate_script`, `get_script_symbols`, `attach_script`, `get_script_metadata`, `create_script_template` |
| **專案** | `get_project_structure`, `get_project_settings`, `set_project_setting`, `list_project_files`, `list_project_resources`, `write_file`, `configure_input_map`, `validate_project` |
| **內省** | `introspect_class`, `list_classes` |
| **動畫** | `create_animation` |
| **內容** | `generate_story`, `import_bgm` |
| **執行** | `get_errors`, `run_scene`, `get_debug_output` |
| **編輯器** | `get_editor_state`, `take_screenshot`, `execute_editor_script`, `create_resource`, `get_selected_node`, `open_scene` |

### 零設定 Claude Code 整合

編輯器啟動時會自動在專案根目錄生成 `.mcp.json`。只需在 Godot 專案目錄下執行 Claude Code，即可自動發現並連接 MCP 伺服器。

```bash
# 1. 用 AI 優化版 Godot 編輯器開啟你的專案
# 2. 在終端機中，切換到專案資料夾
cd your-godot-project/
# 3. 執行 Claude Code — 自動連接 MCP 伺服器
claude
```

### 一鍵除錯

對 Claude Code 說「除錯工具」、「幫我除錯」或「debug」，它會自動：
1. 掃描 Godot 編輯器中的所有錯誤
2. 取得除錯/主控台輸出
3. 執行完整專案驗證
4. 依序修復每個問題
5. 重新驗證，確認零錯誤

### 視覺小說劇情生成

`generate_story` 工具可為 AVG / Galgame / 視覺小說遊戲建立結構化劇情資料：

```json
{
  "path": "res://story/chapter1.json",
  "title": "第一章：相遇",
  "characters": [
    {"name": "Sakura", "display_name": "櫻", "color": "#ff88aa", "description": "女主角"}
  ],
  "scenes": [
    {
      "id": "scene_1",
      "background": "school_gate",
      "bgm": "morning",
      "dialogues": [
        {"character": "Sakura", "text": "早安！今天天氣真好呢。", "emotion": "happy"}
      ],
      "choices": [
        {"text": "和她一起走", "next": "scene_2a"},
        {"text": "自己先走", "next": "scene_2b"}
      ]
    }
  ]
}
```

### 背景音樂匯入

`import_bgm` 工具可將 AudioStreamPlayer 節點加入場景，並自動生成 BGM 控制器腳本，支援淡入/淡出及曲目切換功能。

```json
{
  "scene_path": "res://scenes/title.tscn",
  "audio_path": "res://audio/bgm/title_theme.ogg",
  "node_name": "BGMPlayer",
  "volume_db": -5.0,
  "autoplay": true,
  "loop": true,
  "create_controller": true
}
```

## 從原始碼編譯

```bash
# 前置需求：Python 3.6+、SCons、Visual Studio Build Tools（Windows）
scons platform=windows target=editor -j8
```

編譯後的編輯器位於 `bin/godot.windows.editor.x86_64.exe`。

其他平台的編譯說明，請參閱 [Godot 官方編譯文件](https://docs.godotengine.org/en/latest/engine_details/development/compiling)。

## 架構

```
modules/
├── mcp_server/          # C++ MCP 伺服器模組
│   ├── tools/           # 36 個 MCP 工具實作
│   ├── cli/             # CLI 驗證、靜態分析、API 匯出
│   ├── scene_json/      # 雙向 .tscn <-> JSON 轉換
│   ├── hot_reload/      # 檔案監控與熱重載
│   └── editor/          # 編輯器插件（自動啟動、.mcp.json 生成）
├── gdtest/              # GDScript 單元測試框架
└── gdscript/
    └── language_server/ # 增強版 LSP（語義標記、行內提示）
```

兩條互補的存取路徑：
- **C++ MCP 模組**（連接埠 6550）— 直接 MCP 協定，無外部依賴，適用於 Claude Code CLI
- **GDScript 插件**（連接埠 9080）— 透過 EditorInterface 提供更豐富的編輯器整合，適用於 Claude Desktop

## CLI 工具

```bash
godot --validate-scripts --path /your/project    # 驗證所有 GDScript 檔案
godot --lint-gdscript --path /your/project       # GDScript 靜態分析
godot --export-scene-json res://scene.tscn out.json --path /your/project  # 場景匯出為 JSON
godot --dump-api-json api.json                   # 匯出引擎 API 為 JSON
godot --run-gdtests --path /your/project         # 執行 GDTest 單元測試
```

## 文件

- **[入門指南](docs/getting-started-guide.html)** — 互動式 HTML 指南，附範例說明
- **[CLAUDE.md](CLAUDE.md)** — AI 客戶端完整 MCP 工具參考

## 基於 Godot Engine

此分支基於 [Godot Engine](https://github.com/godotengine/godot)，一款採用 [MIT 授權](https://godotengine.org/license) 的免費開源遊戲引擎。

## 授權條款

MIT 授權 — 與上游 Godot Engine 相同。詳見 [LICENSE.txt](LICENSE.txt)。
