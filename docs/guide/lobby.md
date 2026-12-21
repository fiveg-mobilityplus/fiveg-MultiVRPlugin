# Lobby 安裝與使用

[← 返回文件首頁](../../README.md#目錄)

Lobby 是頭盔上的待機程式（套件名稱 `com.quest.lobby`），由系統方提供。它負責連線場館後台，開始遊戲時由它啟動你的遊戲 APK，遊戲結束後頭盔會回到 Lobby。

**開遊戲前，每台頭盔都必須先安裝 Lobby，並且開著 Lobby。** 沒開 Lobby，後台就叫不起遊戲。

## 下載

[Lobby 資料夾](https://drive.google.com/drive/folders/1_5ZGR_VnQJ6P9skGZ-Hs-CQEoCzxDGWa?usp=sharing)（Google Drive）。請整個資料夾下載，不要只拿單一檔案，腳本只會讀自己旁邊的檔案。

| 檔案 | 用途 |
|---|---|
| `lobby.apk` | Lobby 主程式 |
| `install-quest.bat` | 安裝用，雙擊執行 |
| `set-scene.bat` | 之後單獨更換背景圖用 |
| `adb-windows\` | 內建的 adb，整個子資料夾一起保留，不要拆開 |
| `scene.jpg` | 背景圖（選用）。放了會自動套用，沒放就用 APK 內建的那張 |

資料夾已經內含 adb，不需要安裝 Android SDK。

## 事前準備

- Meta Quest 頭盔，已開啟開發者模式（Developer Mode）。
- Windows 電腦與可以傳輸資料的 USB 線（有些線只能充電）。
- **Meta Oculus ADB Driver**：每台電腦只要裝一次，[下載頁面](https://developer.oculus.com/downloads/package/oculus-adb-drivers/)。沒裝的話電腦抓不到頭盔，這是最常見的安裝失敗原因。

## 安裝

1. USB 接上頭盔，戴上頭盔，按「允許 USB 偵錯」。**一次只接一台頭盔。**
2. 要換背景的話，先把背景圖命名成 `scene.jpg` 放進資料夾。
3. 雙擊 `install-quest.bat`，等它跑完。它會安裝 APK、設定兩個必要權限（使用情況存取、所有檔案存取權）、套用背景圖，然後重新啟動 Lobby。
4. 看到 `Installation complete` 就完成了，按任意鍵關掉視窗。

更新 Lobby：用新的 `lobby.apk` 覆蓋舊檔，再雙擊一次 `install-quest.bat`。背景圖與設定都會保留。

首次啟動如果跳到系統設定頁，請替 Lobby 開啟「使用情況存取」與「所有檔案存取權」再返回。`install-quest.bat` 已經自動設定，正常不會遇到。

## 更換背景圖

不用重裝 APK，也不用重開 Lobby，頭盔畫面約一秒內就會換掉。

1. 把新的背景圖命名成 `scene.jpg`，覆蓋資料夾裡的舊檔（或直接把圖片拖到 `set-scene.bat` 上放開）。
2. 雙擊 `set-scene.bat`，看到 `Done.` 就完成了。

要換回 APK 內建的背景：在資料夾開啟命令視窗，執行 `set-scene.bat --reset`。

背景圖規格：

- 必須是等距圓柱（equirectangular）全景圖，長寬比剛好 **2:1**，否則會被拉伸變形。
- 建議 6144×3072。解析度太低在頭盔裡會很糊。
- JPG 或 PNG 都可以，PNG 也可以命名成 `scene.png`。

## 疑難排解

| 狀況 | 處理 |
|---|---|
| `No authorized Quest headset is connected` | 1. 先確認裝了 Meta Oculus ADB Driver（九成是這個）<br>2. 頭盔已開啟開發者模式，戴上頭盔按過「允許 USB 偵錯」<br>3. 換一條可以傳輸資料的 USB 線 |
| 想確認電腦有沒有抓到頭盔 | 在資料夾開啟命令視窗，執行 `adb-windows\adb.exe devices`，清單裡有 `device` 字樣就是有抓到 |
| `install-quest.bat` 一閃就關掉 | 確認是用雙擊執行。還是一閃就關，代表資料夾沒有完整下載 |
| 背景圖沒有變 | 確認檔名是 `scene.jpg`（不是 `scene.jpg.jpg`），而且和 `set-scene.bat` 放在同一層 |

移除 Lobby：在資料夾開啟命令視窗，執行 `adb-windows\adb.exe uninstall com.quest.lobby`。

[← 返回文件首頁](../../README.md#目錄)
