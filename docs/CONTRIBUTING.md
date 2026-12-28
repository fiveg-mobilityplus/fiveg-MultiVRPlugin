# 文件維護規範

[← 返回文件首頁](../README.md#目錄)

FreeRoam Studio 的 Unreal 與 Unity repo 使用同一套文件架構。**本檔與 `check-docs.py` 在兩個 repo 必須內容相同**，修改時請兩邊一起更新。

| repo | 文件根目錄 |
|---|---|
| [fiveg-MultiVRPlugin](https://github.com/fiveg-mobilityplus/fiveg-MultiVRPlugin)（Unreal） | `docs/` |
| [multivr-unity-sdk](https://github.com/fiveg-mobilityplus/multivr-unity-sdk)（Unity） | `Documentation~/` |

Unity 的資料夾名稱必須以 `~` 結尾，Unity 才不會把文件和圖片匯入使用者的專案。

## 頁面架構

`README.md` 是唯一的首頁，依序放：一句話介紹、另一個引擎的連結、hero 圖、主要能力、必讀提醒、目錄。細節都放在 `guide/`，不要寫回 README。

| 檔案 | 內容 | Unreal | Unity |
|---|---|:-:|:-:|
| `system.md` | 整合路線、系統架構、時序、各功能由誰負責 | ✓ | ✓ |
| `installation.md` | 環境需求、安裝步驟、目錄結構 | ✓ | ✓ |
| `headset.md` | 單台頭盔接線與首次定位 | ✓ | ✓ |
| `multiplayer.md` | 多人同步、場館指令、結束流程 | ✓ | ✓ |
| `content-server.md` | Content Server 要接收的指令、回報的狀態與範例程式 | | ✓ |
| `delivery.md` | 打包、權限、場地驗收 | ✓ | ✓ |
| `troubleshooting.md` | Log 與疑難排解 | ✓ | ✓ |
| `api.md` | 函式、欄位與資料型別 | ✓ | ✓ |
| `events.md` | 事件與緊急警報 UI | ✓ | ✓ |
| `slam.md` | 定位行為與參數 | ✓ | ✓ |
| `xr-performance.md` | 效能設定與 Meta XR | ✓ | ✓ |
| `example.md` | 範例與 AI agent 安裝 | ✓ | ✓ |
| `protocol.md` | 與後台的訊息格式 | ✓ | |
| `lobby.md` | 頭盔待機程式 | ✓ | |
| `galaxy.md` | 素材庫 | ✓ | |

新增頁面時，兩個引擎都有的功能使用相同檔名，並加進 README 目錄與上表。

## 每頁的格式

- 第一行是 `# 標題`，接著是返回首頁的連結；頁尾再放一次同樣的連結。
- 標題逐級使用，不跳級。改標題會改變錨點，請一併更新連到它的連結。
- 流程頁先放流程圖，再用相同編號的步驟說明。**步驟有增減時，圖要一起改。**
- 每個步驟都要讓讀者知道怎麼確認成功。會造成嚴重後果的事項用引用區塊（`>`）標示。
- 規格、參數與症狀用表格，操作用編號步驟。

## 用詞

| 使用 | 不使用 |
|---|---|
| 後台、Local Server（場館後台） | 伺服器（指後台時） |
| Content APK（頭盔上的遊戲） | client、客戶端 |
| 首次定位 | 初始化定位、第一次校正 |
| 標記、ArUco marker | QR code |
| 系統方（提供後台與場地的一方） | 我們、廠商 |

一律使用台灣正體中文。程式識別字、選單名稱與檔名保留原文並加上反引號或粗體。

## 圖片

- 圖片放在 `images/multivr/`，流程圖使用 SVG，畫面截圖使用 PNG 或 WebP。
- 兩個 repo 共用 hero 圖 `freeroam-studio.webp`，更新時兩邊一起替換。
- 每張圖都要有替代文字，SVG 要有 `<title>` 與 `<desc>`。流程圖要加上連到原圖的連結，方便放大。
- 新圖請複製現有 SVG 修改，並維持下列配色：

| 用途 | 填色 | 外框 |
|---|---|---|
| 背景／群組 | `#101b2a`／`#172537` | 無／`#455a72` |
| 一般節點 | `#202c39` | `#81909f` |
| 重點步驟 | `#d9edff` | `#70b7fa` |
| 開發者交付的內容 | `#d9edff` | `#ef4444` |
| 連線 | `#a9c2d8` | |

## 發布版本時

1. 核對 `installation.md` 的版本、環境需求與下載連結。
2. 核對 `api.md`、`events.md` 與實際的公開介面，刪除已移除的項目。
3. 核對給 AI agent 的指引與 `installation.md` 的步驟一致。
   - Unreal：`Plugins/MultiVR/README.md`、`AGENT_INSTALL.md`、`AGENT_NODES.md`。這些檔案若由匯出腳本產生，來源也要同步修改，否則下次匯出會蓋掉。
   - Unity：`.claude/skills/install-multivr-sdk/SKILL.md`，並更新 `CHANGELOG.md` 與文件中的版本號。
4. 在 repo 根目錄執行檢查，全部通過再提交：

   ```
   python docs/check-docs.py --external             # Unreal
   python Documentation~/check-docs.py --external   # Unity
   ```

[← 返回文件首頁](../README.md#目錄)
