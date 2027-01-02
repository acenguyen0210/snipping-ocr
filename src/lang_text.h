/* Every text the user sees, in every language. One row per text:
 *   X(name, 简体中文, 繁體中文, English, 日本語, 한국어, Français, Deutsch, Español, Tiếng Việt)
 * Included several times with different X (lang.h: the numbers S_<name>; lang.c: the
 * texts; lang.inc: the numbers for the assembly). Each program has its own rows:
 * sniplite.com (CONSOLE), the installer (SETUP), sniplite.exe (neither).
 * A row's texts take the same % arguments in the same order. */

#if defined(CONSOLE)

X(HELP,
  "：又快又轻的截图工具\n"
  "\n"
  "  sniplite                     启动（已启动就看状态）\n"
  "  sniplite capture             开始截图，和按 F1 一样\n"
  "  sniplite capture --full --out a.png        整个屏幕存成文件\n"
  "  sniplite capture --rect 0,0,800,600        截这块区域到剪贴板\n"
  "  sniplite record [--pick|--full|--stop]     录屏（自动缩放到点击处）\n"
  "  sniplite pin [图片]          贴到屏幕，不给图片就贴剪贴板\n"
  "  sniplite ocr                 框选一块区域识别文字，加 --copy 直接复制\n"
  "  sniplite settings            打开首选项\n"
  "  sniplite update              检查更新，加 --install 直接装上新版本\n"
  "  sniplite status              看状态\n"
  "  sniplite quit                退出\n"
  "\n"
  "小提示：\n"
  "  capture 还能加 --clip（复制）、--pin（贴图），可以一起用\n"
  "  start 可以临时换热键：--hotkey Ctrl+Alt+A（另有 --pin-hotkey、--toggle-hotkey）\n"
  "  start --gdi 用省内存的截屏方式，--dxgi 换回最快的\n"
  "  任何命令加 --json，输出给程序读\n"
  "\n"
  "退出码：0 成功，1 失败，2 参数不对，3 没在运行，4 没东西可贴，5 热键被占用\n",

  "：又快又輕的截圖工具\n"
  "\n"
  "  sniplite                     啟動（已啟動就看狀態）\n"
  "  sniplite capture             開始截圖，和按 F1 一樣\n"
  "  sniplite capture --full --out a.png        整個螢幕存成檔案\n"
  "  sniplite capture --rect 0,0,800,600        截這塊區域到剪貼簿\n"
  "  sniplite record [--pick|--full|--stop]     錄影（自動縮放點擊處）\n"
  "  sniplite pin [圖片]          貼到螢幕，不給圖片就貼剪貼簿\n"
  "  sniplite ocr                 框選一塊區域辨識文字，加 --copy 直接複製\n"
  "  sniplite settings            開啟偏好設定\n"
  "  sniplite update              檢查更新，加 --install 直接裝上新版本\n"
  "  sniplite status              看狀態\n"
  "  sniplite quit                結束\n"
  "\n"
  "小提示：\n"
  "  capture 還能加 --clip（複製）、--pin（貼圖），可以一起用\n"
  "  start 可以臨時換快速鍵：--hotkey Ctrl+Alt+A（另有 --pin-hotkey、--toggle-hotkey）\n"
  "  start --gdi 用省記憶體的截圖方式，--dxgi 換回最快的\n"
  "  任何指令加 --json，輸出給程式讀\n"
  "\n"
  "結束代碼：0 成功，1 失敗，2 參數不對，3 沒在執行，4 沒東西可貼，5 快速鍵被佔用\n",

  ": fast, light screenshots\n"
  "\n"
  "  sniplite                     start (shows the status if already running)\n"
  "  sniplite capture             start a capture, like pressing F1\n"
  "  sniplite capture --full --out a.png        save the whole screen to a file\n"
  "  sniplite capture --rect 0,0,800,600        copy that area to the clipboard\n"
  "  sniplite record [--pick|--full|--stop]     screen recording with auto-zoom\n"
  "  sniplite pin [image]         pin an image, or the clipboard without one\n"
  "  sniplite ocr                 select an area and read its text; --copy copies it at once\n"
  "  sniplite dict [word]         open offline dictionary (or look up a word)\n"
  "  sniplite settings            open Settings\n"
  "  sniplite update              check for updates; --install installs the new version\n"
  "  sniplite status              show the status\n"
  "  sniplite quit                quit\n"
  "\n"
  "Tips:\n"
  "  capture also takes --clip (copy) and --pin (pin), together if you like\n"
  "  start can set hotkeys for this run: --hotkey Ctrl+Alt+A (also --pin-hotkey, --toggle-hotkey)\n"
  "  start --gdi uses the low-memory capture mode, --dxgi goes back to the fastest\n"
  "  add --json to any command for output a program can read\n"
  "\n"
  "Exit codes: 0 ok, 1 failed, 2 bad arguments, 3 not running, 4 nothing to pin, 5 hotkey in use\n",

  "：軽くて速いスクリーンショットツール\n"
  "\n"
  "  sniplite                     起動（起動済みなら状態を表示）\n"
  "  sniplite capture             キャプチャ開始（F1 と同じ）\n"
  "  sniplite capture --full --out a.png        画面全体をファイルに保存\n"
  "  sniplite capture --rect 0,0,800,600        この範囲をクリップボードにコピー\n"
  "  sniplite record [--pick|--full|--stop]     画面録画（クリック自動ズーム対応）\n"
  "  sniplite pin [画像]          画像をピン留め（省略時はクリップボード）\n"
  "  sniplite ocr                 範囲を選んで文字を読み取る。--copy でそのままコピー\n"
  "  sniplite settings            設定を開く\n"
  "  sniplite update              更新を確認（--install で新バージョンをインストール）\n"
  "  sniplite status              状態を表示\n"
  "  sniplite quit                終了\n"
  "\n"
  "ヒント：\n"
  "  capture には --clip（コピー）と --pin（ピン留め）も付けられます（併用可）\n"
  "  start でホットキーを一時変更：--hotkey Ctrl+Alt+A（--pin-hotkey、--toggle-hotkey も）\n"
  "  start --gdi は省メモリ方式、--dxgi で最速の方式に戻します\n"
  "  どのコマンドも --json でプログラム向けの出力になります\n"
  "\n"
  "終了コード：0 成功、1 失敗、2 引数エラー、3 未起動、4 ピン留め対象なし、5 ホットキー使用中\n",

  ": 가볍고 빠른 화면 캡처 도구\n"
  "\n"
  "  sniplite                     시작 (실행 중이면 상태 표시)\n"
  "  sniplite capture             캡처 시작 (F1과 같음)\n"
  "  sniplite capture --full --out a.png        전체 화면을 파일로 저장\n"
  "  sniplite capture --rect 0,0,800,600        이 영역을 클립보드에 복사\n"
  "  sniplite record [--pick|--full|--stop]     화면 녹화 (클릭 자동 줌)\n"
  "  sniplite pin [이미지]        화면에 고정 (이미지가 없으면 클립보드)\n"
  "  sniplite ocr                 영역을 선택해 텍스트 인식, --copy 는 바로 복사\n"
  "  sniplite settings            설정 열기\n"
  "  sniplite update              업데이트 확인 (--install로 새 버전 설치)\n"
  "  sniplite status              상태 표시\n"
  "  sniplite quit                종료\n"
  "\n"
  "팁:\n"
  "  capture에 --clip(복사), --pin(고정)을 함께 쓸 수 있습니다\n"
  "  start로 단축키를 임시 변경: --hotkey Ctrl+Alt+A (--pin-hotkey, --toggle-hotkey도 가능)\n"
  "  start --gdi는 메모리 절약 방식을 쓰고, --dxgi는 가장 빠른 방식으로 되돌립니다\n"
  "  어떤 명령이든 --json을 붙이면 프로그램용 출력이 됩니다\n"
  "\n"
  "종료 코드: 0 성공, 1 실패, 2 잘못된 인수, 3 실행 중 아님, 4 고정할 것 없음, 5 단축키 사용 중\n",

  " : des captures d'écran rapides et légères\n"
  "\n"
  "  sniplite                     démarrer (ou afficher l'état si déjà lancé)\n"
  "  sniplite capture             lancer une capture, comme avec F1\n"
  "  sniplite capture --full --out a.png        enregistrer tout l'écran dans un fichier\n"
  "  sniplite capture --rect 0,0,800,600        copier cette zone dans le presse-papiers\n"
  "  sniplite record [--pick|--full|--stop]     enregistrement vidéo avec zoom auto\n"
  "  sniplite pin [image]         épingler une image, sinon le presse-papiers\n"
  "  sniplite ocr                 sélectionner une zone et lire son texte ; --copy le copie aussitôt\n"
  "  sniplite settings            ouvrir les préférences\n"
  "  sniplite update              chercher une mise à jour ; --install l'installe\n"
  "  sniplite status              afficher l'état\n"
  "  sniplite quit                quitter\n"
  "\n"
  "Astuces :\n"
  "  capture accepte aussi --clip (copier) et --pin (épingler), ensemble si besoin\n"
  "  start peut changer les raccourcis pour cette fois : --hotkey Ctrl+Alt+A (aussi --pin-hotkey, --toggle-hotkey)\n"
  "  start --gdi choisit la capture économe en mémoire, --dxgi revient à la plus rapide\n"
  "  ajoutez --json à une commande pour une sortie lisible par un programme\n"
  "\n"
  "Codes de sortie : 0 succès, 1 échec, 2 arguments invalides, 3 non lancé, 4 rien à épingler, 5 raccourci déjà pris\n",

  ": schnelles, schlankes Screenshot-Tool\n"
  "\n"
  "  sniplite                     starten (zeigt den Status, wenn es schon läuft)\n"
  "  sniplite capture             Aufnahme starten, wie mit F1\n"
  "  sniplite capture --full --out a.png        ganzen Bildschirm in eine Datei speichern\n"
  "  sniplite capture --rect 0,0,800,600        diesen Bereich in die Zwischenablage kopieren\n"
  "  sniplite record [--pick|--full|--stop]     Bildschirmaufnahme mit Auto-Zoom\n"
  "  sniplite pin [Bild]          Bild anheften, ohne Bild die Zwischenablage\n"
  "  sniplite ocr                 Bereich wählen und Text erkennen; --copy kopiert ihn sofort\n"
  "  sniplite settings            Einstellungen öffnen\n"
  "  sniplite update              nach Updates suchen; --install installiert die neue Version\n"
  "  sniplite status              Status anzeigen\n"
  "  sniplite quit                beenden\n"
  "\n"
  "Tipps:\n"
  "  capture kennt auch --clip (kopieren) und --pin (anheften), auch zusammen\n"
  "  start kann Tastenkürzel für diesen Lauf setzen: --hotkey Ctrl+Alt+A (auch --pin-hotkey, --toggle-hotkey)\n"
  "  start --gdi nimmt den sparsamen Aufnahmemodus, --dxgi wieder den schnellsten\n"
  "  mit --json liefert jeder Befehl eine Ausgabe für Programme\n"
  "\n"
  "Exitcodes: 0 ok, 1 Fehler, 2 falsche Argumente, 3 läuft nicht, 4 nichts zum Anheften, 5 Tastenkürzel belegt\n",

  ": capturas de pantalla rápidas y ligeras\n"
  "\n"
  "  sniplite                     iniciar (o ver el estado si ya está en ejecución)\n"
  "  sniplite capture             iniciar una captura, como con F1\n"
  "  sniplite capture --full --out a.png        guardar toda la pantalla en un archivo\n"
  "  sniplite capture --rect 0,0,800,600        copiar esa zona al portapapeles\n"
  "  sniplite record [--pick|--full|--stop]     grabar pantalla con zoom automático\n"
  "  sniplite pin [imagen]        fijar una imagen o, sin ella, el portapapeles\n"
  "  sniplite ocr                 seleccionar una zona y leer su texto; --copy lo copia al momento\n"
  "  sniplite settings            abrir los ajustes\n"
  "  sniplite update              buscar actualizaciones; --install instala la nueva versión\n"
  "  sniplite status              ver el estado\n"
  "  sniplite quit                salir\n"
  "\n"
  "Consejos:\n"
  "  capture también admite --clip (copiar) y --pin (fijar), juntos si quieres\n"
  "  start puede cambiar los atajos para esta vez: --hotkey Ctrl+Alt+A (también --pin-hotkey, --toggle-hotkey)\n"
  "  start --gdi usa el modo ligero, --dxgi vuelve al rápido\n"
  "  añade --json a cualquier comando para una salida legible por programas\n"
  "\n"
  "Códigos de salida: 0 correcto, 1 error, 2 argumentos incorrectos, 3 no iniciado, 4 nada que fijar, 5 atajo en uso\n",

  ": công cụ chụp ảnh màn hình và dịch nhanh gọn nhẹ\n\n  sniplite                     khởi động (hiện trạng thái nếu đang chạy)\n  sniplite capture             bắt đầu chụp ảnh, giống nhấn F1\n  sniplite capture --full --out a.png        lưu toàn màn hình thành tệp\n  sniplite capture --rect 0,0,800,600        chụp vùng này vào bộ nhớ tạm\n  sniplite record [--pick|--full|--stop]     quay màn hình tự động zoom khi bấm chuột\n  sniplite pin [ảnh]           ghim ảnh lên màn hình, bỏ trống để ghim bộ nhớ tạm\n  sniplite ocr                 chọn vùng để nhận diện chữ; --copy để sao chép ngay\n  sniplite translate [chữ]     mở cửa sổ dịch hoặc dịch nhanh văn bản\n  sniplite dict [từ]           mở từ điển ngoại tuyến (hoặc tra trực tiếp từ)\n  sniplite settings            mở Cài đặt\n  sniplite update              kiểm tra cập nhật; --install để cài bản mới\n  sniplite status              xem trạng thái\n  sniplite quit                thoát\n\nMẹo:\n  capture có thể kèm --clip (sao chép) và --pin (ghim), dùng cùng lúc được\n  start đổi phím tắt tạm thời: --hotkey Ctrl+Alt+A (còn có --pin-hotkey, --toggle-hotkey)\n  start --gdi dùng chế độ tiết kiệm RAM, --dxgi quay về chế độ nhanh nhất\n  thêm --json vào bất kỳ lệnh nào để xuất định dạng cho chương trình đọc\n\nMã thoát: 0 thành công, 1 thất bại, 2 sai tham số, 3 chưa chạy, 4 không có gì để ghim, 5 trùng phím tắt\n")

X(NO_EXE,
  "找不到 sniplite.exe，它必须和 sniplite.com 放在同一个文件夹里\n",
  "找不到 sniplite.exe，它必須和 sniplite.com 放在同一個資料夾裡\n",
  "sniplite.exe not found. It must be in the same folder as sniplite.com\n",
  "sniplite.exe が見つかりません。sniplite.com と同じフォルダーに置いてください\n",
  "sniplite.exe를 찾을 수 없습니다. sniplite.com과 같은 폴더에 있어야 합니다\n",
  "sniplite.exe introuvable. Il doit être dans le même dossier que sniplite.com\n",
  "sniplite.exe nicht gefunden. Es muss im selben Ordner wie sniplite.com liegen\n",
  "No se encuentra sniplite.exe. Debe estar en la misma carpeta que sniplite.com\n",
  "Không tìm thấy sniplite.exe. Tệp phải nằm cùng thư mục với sniplite.com\n")
X(CANNOT_START,
  "无法启动 sniplite.exe\n", "無法啟動 sniplite.exe\n", "Cannot start sniplite.exe\n",
  "sniplite.exe を起動できません\n", "sniplite.exe를 시작할 수 없습니다\n",
  "Impossible de lancer sniplite.exe\n", "sniplite.exe lässt sich nicht starten\n",
  "No se puede iniciar sniplite.exe\n",
  "Không thể khởi chạy sniplite.exe\n")
X(START_FAILED,
  "sniplite.exe 没有正常启动\n", "sniplite.exe 沒有正常啟動\n", "sniplite.exe did not start properly\n",
  "sniplite.exe が正常に起動しませんでした\n", "sniplite.exe가 제대로 시작되지 않았습니다\n",
  "sniplite.exe n'a pas démarré correctement\n", "sniplite.exe ist nicht richtig gestartet\n",
  "sniplite.exe no se inició correctamente\n",
  "sniplite.exe không khởi động đúng cách\n")
X(UPD_USAGE,
  "用法：sniplite update [--install] [--json]\n", "用法：sniplite update [--install] [--json]\n",
  "Usage: sniplite update [--install] [--json]\n", "使い方：sniplite update [--install] [--json]\n",
  "사용법: sniplite update [--install] [--json]\n", "Usage : sniplite update [--install] [--json]\n",
  "Aufruf: sniplite update [--install] [--json]\n", "Uso: sniplite update [--install] [--json]\n",
  "Cách dùng: sniplite update [--install] [--json]\n")
X(DOWNLOADING,
  "正在下载新版本...\n", "正在下載新版本...\n", "Downloading the new version...\n",
  "新バージョンをダウンロード中...\n", "새 버전 다운로드 중...\n",
  "Téléchargement de la nouvelle version...\n", "Neue Version wird heruntergeladen...\n",
  "Descargando la nueva versión...\n",
  "Đang tải xuống phiên bản mới...\n")
X(UPDATED,
  "已更新到 %s\n", "已更新到 %s\n", "Updated to %s\n", "%s に更新しました\n", "업데이트 완료: %s\n",
  "Mis à jour vers %s\n", "Auf %s aktualisiert\n", "Actualizado a %s\n",
  "Đã cập nhật lên %s\n")
X(NET_FAILED,
  "检查失败，请检查网络\n", "檢查失敗，請確認網路\n", "Check failed. Is the network up?\n",
  "確認に失敗しました。ネットワークを確認してください\n", "확인 실패. 네트워크를 확인하세요\n",
  "Échec de la recherche. Vérifiez le réseau\n", "Suche fehlgeschlagen. Netzwerk prüfen\n",
  "Error al buscar. Revisa la conexión\n",
  "Kiểm tra thất bại. Vui lòng kiểm tra kết nối mạng\n")
X(UPD_FAILED,
  "更新失败，请稍后再试\n", "更新失敗，請稍後再試\n", "Update failed. Try again later\n",
  "更新に失敗しました。後でもう一度お試しください\n", "업데이트 실패. 나중에 다시 시도하세요\n",
  "Échec de la mise à jour. Réessayez plus tard\n", "Update fehlgeschlagen. Später erneut versuchen\n",
  "Error al actualizar. Inténtalo más tarde\n",
  "Cập nhật thất bại. Vui lòng thử lại sau\n")
X(NEWER,
  "有新版本 %s（现在是 %s），运行 sniplite update --install 安装\n",
  "有新版本 %s（現在是 %s），執行 sniplite update --install 安裝\n",
  "New version %s (this is %s). Run sniplite update --install to install it\n",
  "新バージョン %s があります（現在は %s）。sniplite update --install でインストールできます\n",
  "새 버전 %s (현재 %s). sniplite update --install로 설치하세요\n",
  "Nouvelle version %s (actuelle : %s). Lancez sniplite update --install pour l'installer\n",
  "Neue Version %s (installiert: %s). Mit sniplite update --install installieren\n",
  "Nueva versión %s (actual: %s). Ejecuta sniplite update --install para instalarla\n",
  "Có phiên bản mới %s (hiện tại %s). Chạy sniplite update --install để cài đặt\n")
X(NO_RELEASE,
  "还没有发布的版本\n", "還沒有發布的版本\n", "No release yet\n", "まだリリースがありません\n",
  "아직 공개된 버전이 없습니다\n", "Aucune version publiée\n", "Noch keine Version veröffentlicht\n",
  "Aún no hay versiones\n",
  "Chưa có phiên bản nào được phát hành\n")
X(LATEST,
  "已是最新版本 %s\n", "已是最新版本 %s\n", "%s is the latest version\n", "%s は最新バージョンです\n",
  "최신 버전입니다 (%s)\n", "%s est la dernière version\n", "%s ist die neueste Version\n",
  "%s es la última versión\n",
  "%s là phiên bản mới nhất\n")
X(NOT_RUNNING,
  "sniplite 没有在运行\n", "sniplite 沒有在執行\n", "sniplite is not running\n",
  "sniplite は起動していません\n", "sniplite가 실행 중이 아닙니다\n", "sniplite n'est pas lancé\n",
  "sniplite läuft nicht\n", "sniplite no está en ejecución\n",
  "sniplite hiện chưa chạy\n")
X(NO_CONNECT,
  "无法连接 sniplite 后台进程\n", "無法連線到 sniplite 背景處理程序\n",
  "Cannot reach the sniplite background process\n", "sniplite のバックグラウンドプロセスに接続できません\n",
  "sniplite 백그라운드 프로세스에 연결할 수 없습니다\n",
  "Impossible de joindre le processus d'arrière-plan de sniplite\n",
  "Der Hintergrundprozess von sniplite ist nicht erreichbar\n",
  "No se puede conectar con el proceso en segundo plano de sniplite\n",
  "Không thể kết nối với tiến trình nền sniplite\n")

#elif defined(SETUP)

X(FONT, "Microsoft YaHei UI", "Microsoft JhengHei UI", "Segoe UI", "Yu Gothic UI", "Malgun Gothic", "Segoe UI",
  "Segoe UI", "Segoe UI",
  "Segoe UI")
X(S_CAPTION,
  "安装 sniplite", "安裝 sniplite", "Install sniplite", "sniplite のインストール", "sniplite 설치",
  "Installer sniplite", "sniplite installieren", "Instalar sniplite",
  "Cài đặt sniplite")
X(S_SUB,
  "极度轻量的快速截图贴图工具", "極度輕量的快速截圖貼圖工具", "A tiny, fast screenshot and pin tool",
  "超軽量で高速なスクリーンショット＆ピン留めツール", "아주 가볍고 빠른 화면 캡처, 고정 도구",
  "Captures et épingles, ultralégères et rapides", "Winzig und schnell: Screenshots und Pins",
  "Capturar y fijar, rápido y ultraligero",
  "Công cụ chụp ảnh, ghim và dịch nhanh siêu nhẹ")
X(S_PATH,
  "安装到 %s", "安裝到 %s", "Install to %s", "インストール先：%s", "설치 위치: %s", "Installer dans %s",
  "Installieren in %s", "Instalar en %s",
  "Cài đặt vào %s")
X(S_BROWSE,
  "更改位置…", "變更位置…", "Change folder…", "場所を変更…", "위치 변경…", "Changer le dossier…",
  "Ordner ändern…", "Cambiar carpeta…",
  "Đổi thư mục…")
X(S_AUTOSTART,
  "开机启动", "開機啟動", "Start with Windows", "Windows 起動時に実行", "Windows 시작 시 실행",
  "Lancer au démarrage", "Mit Windows starten", "Iniciar con Windows",
  "Khởi động cùng Windows")
X(S_OCR,
  "同时安装文字识别模块（另下载 12 MB）", "同時安裝文字辨識模組（另下載 12 MB）", "Also install text recognition (12 MB download)",
  "文字認識モジュールも導入 (12 MB ダウンロード)", "텍스트 인식 모듈도 설치 (12 MB 다운로드)",
  "Installer aussi la reconnaissance de texte (12 Mo)", "Texterkennung mitinstallieren (12 MB Download)",
  "Instalar también el reconocimiento de texto (12 MB)",
  "Cài thêm mô-đun nhận diện chữ OCR (tải thêm 12 MB)")
X(S_INSTALL, "安装", "安裝", "Install", "インストール", "설치", "Installer", "Installieren", "Instalar",
  "Cài đặt")
X(S_CANCEL, "取消", "取消", "Cancel", "キャンセル", "취소", "Annuler", "Abbrechen", "Cancelar",
  "Hủy")
X(S_DONE_OWN,
  "装好了，sniplite 已在后台运行。", "裝好了，sniplite 已在背景執行。",
  "Done. sniplite is running in the background.", "完了しました。sniplite はバックグラウンドで実行中です。",
  "설치 완료. sniplite가 백그라운드에서 실행 중입니다.", "C'est prêt. sniplite tourne en arrière-plan.",
  "Fertig. sniplite läuft im Hintergrund.", "Listo. sniplite se ejecuta en segundo plano.",
  "Hoàn tất. sniplite đang chạy ở chế độ nền.")
X(S_DONE,
  "装好了，按 F1 截图，按 F3 贴图。", "裝好了，按 F1 截圖，按 F3 貼圖。",
  "Done. Press F1 to capture, F3 to pin.", "完了しました。F1 でキャプチャ、F3 でピン留めできます。",
  "설치 완료. 캡처는 F1, 고정은 F3입니다.", "C'est prêt. F1 pour capturer, F3 pour épingler.",
  "Fertig. F1 zum Aufnehmen, F3 zum Anheften.", "Listo. F1 para capturar, F3 para fijar.",
  "Hoàn tất. Nhấn F1 để chụp, F3 để ghim, Ctrl+Q để dịch.")
X(S_FINISH, "完成", "完成", "Finish", "完了", "완료", "Terminer", "Fertig", "Finalizar",
  "Xong")
X(S_FAILED,
  "安装失败：无法写入程序文件。", "安裝失敗：無法寫入程式檔案。",
  "Install failed: cannot write the program files.",
  "インストールに失敗しました。プログラムファイルを書き込めません。",
  "설치 실패: 프로그램 파일을 쓸 수 없습니다.",
  "Échec de l'installation : impossible d'écrire les fichiers du programme.",
  "Installation fehlgeschlagen: Programmdateien lassen sich nicht schreiben.",
  "Error al instalar: no se pueden escribir los archivos del programa.",
  "Cài đặt thất bại: không thể ghi tệp chương trình.")
/* also the name of the Start menu shortcut (install.h) */
X(UNINST_TITLE,
  "卸载 sniplite", "解除安裝 sniplite", "Uninstall sniplite", "sniplite のアンインストール", "sniplite 제거",
  "Désinstaller sniplite", "sniplite deinstallieren", "Desinstalar sniplite",
  "Gỡ cài đặt sniplite")

#else

/* the font of every window and of the text drawn on screenshots and pins */
X(FONT, "Microsoft YaHei UI", "Microsoft JhengHei UI", "Segoe UI", "Yu Gothic UI", "Malgun Gothic", "Segoe UI",
  "Segoe UI", "Segoe UI",
  "Segoe UI")

/* ---- replies to commands (main.c) ---- */
X(ERR_MISSING_VALUE,
  "%s 后面缺少参数值\n", "%s 後面缺少參數值\n", "%s needs a value\n", "%s に値がありません\n",
  "%s 뒤에 값이 없습니다\n", "%s : valeur manquante\n", "%s braucht einen Wert\n", "%s necesita un valor\n",
  "%s thiếu giá trị tham số\n")
X(ERR_UNKNOWN_ARG,
  "不认识的参数：%s（用 sniplite help 查看用法）\n", "未知的參數：%s（用 sniplite help 查看用法）\n",
  "Unknown option: %s (see sniplite help)\n", "不明なオプション：%s（使い方は sniplite help）\n",
  "알 수 없는 옵션: %s (sniplite help 참고)\n", "Option inconnue : %s (voir sniplite help)\n",
  "Unbekannte Option: %s (siehe sniplite help)\n", "Opción desconocida: %s (ver sniplite help)\n",
  "Tham số không hợp lệ: %s (xem sniplite help)\n")
X(ERR_BAD_HOTKEY,
  "无法识别的热键：%s（例：F1、Ctrl+Alt+A、Shift+F3、none）\n",
  "無法辨識的快速鍵：%s（例：F1、Ctrl+Alt+A、Shift+F3、none）\n",
  "Bad hotkey: %s (e.g. F1, Ctrl+Alt+A, Shift+F3, none)\n",
  "無効なホットキー：%s（例：F1、Ctrl+Alt+A、Shift+F3、none）\n",
  "잘못된 단축키: %s (예: F1, Ctrl+Alt+A, Shift+F3, none)\n",
  "Raccourci invalide : %s (ex. F1, Ctrl+Alt+A, Shift+F3, none)\n",
  "Ungültiges Tastenkürzel: %s (z. B. F1, Ctrl+Alt+A, Shift+F3, none)\n",
  "Atajo no válido: %s (p. ej. F1, Ctrl+Alt+A, Shift+F3, none)\n",
  "Phím tắt không hợp lệ: %s (VD: F1, Ctrl+Alt+A, Shift+F3, none)\n")
X(ERR_GDI_DXGI,
  "--gdi 和 --dxgi 只能选一个\n", "--gdi 和 --dxgi 只能選一個\n", "Use --gdi or --dxgi, not both\n",
  "--gdi と --dxgi は同時に使えません\n", "--gdi와 --dxgi는 함께 쓸 수 없습니다\n",
  "--gdi ou --dxgi, pas les deux\n", "Nur --gdi oder --dxgi, nicht beides\n", "Usa --gdi o --dxgi, no ambos\n",
  "Chỉ được chọn --gdi hoặc --dxgi, không dùng cả hai\n")
/* status: the hotkey labels in the order of HK_*, at most 15 columns wide */
X(ST_HK_CAPTURE,
  "截图热键", "截圖快速鍵", "Capture key", "キャプチャキー", "캡처 단축키", "Touche capture", "Aufnahmetaste",
  "Atajo capturar",
  "Phím chụp ảnh")
X(ST_HK_QUICK,
  "快速截屏热键", "快速截圖快速鍵", "Quick capture", "クイック撮影", "빠른 캡처", "Capture rapide", "Schnellaufnahme",
  "Captura rápida",
  "Chụp nhanh")
X(ST_HK_PIN,
  "贴图热键", "貼圖快速鍵", "Pin key", "ピン留めキー", "고정 단축키", "Touche épingle", "Pin-Taste",
  "Atajo fijar",
  "Phím ghim ảnh")
X(ST_HK_TOGGLE,
  "显示/隐藏贴图", "隱藏/顯示貼圖", "Show/hide pins", "ピン表示切替", "고정 표시/숨김", "Voir/masquer",
  "Pins ein/aus", "Ver/ocultar",
  "Ẩn/hiện ghim")
X(ST_HK_OCR, "识别文字热键", "辨識文字快速鍵", "Read text key", "文字認識キー", "인식 단축키", "Touche texte", "Texttaste", "Atajo texto",
  "Đọc chữ OCR")
X(ST_HK_OCRCOPY, "复制文字热键", "複製文字快速鍵", "Copy text key", "文字コピーキー", "복사 단축키", "Touche copie", "Kopiertaste",
  "Atajo copiar",
  "Chép chữ OCR")
X(ST_HK_TRANS_POPUP,
  "划词翻译热键", "劃詞翻譯快速鍵", "Quick translate", "ポップアップ翻訳", "빠른 번역", "Trad. rapide", "Schnellübers.", "Trad. rápida", "Dịch nhanh")
X(ST_HK_TRANS_WIN,
  "翻译窗口热键", "翻譯視窗快速鍵", "Translator key", "翻訳ウィンドウ", "번역 창", "Fenêtre trad.", "Übersetzer", "Traductor", "Cửa sổ dịch")
X(ST_HK_RECORD,
  "录屏热键", "錄影快速鍵", "Record key", "録画キー", "녹화 단축키", "Touche enreg.", "Aufnahmetaste", "Atajo grabar", "Phím quay màn hình")
X(ST_HK_DICT,
  "词典热键", "詞典快速鍵", "Dictionary key", "辞書キー", "사전 단축키", "Touche dico", "Wörterbuch", "Diccionario", "Phím từ điển")
X(ST_RUNNING,
  "sniplite %s 正在后台运行（PID %lu）\n", "sniplite %s 正在背景執行（PID %lu）\n",
  "sniplite %s is running (PID %lu)\n", "sniplite %s 実行中（PID %lu）\n", "sniplite %s 실행 중 (PID %lu)\n",
  "sniplite %s est lancé (PID %lu)\n", "sniplite %s läuft (PID %lu)\n", "sniplite %s en ejecución (PID %lu)\n",
  "sniplite %s đang chạy nền (PID %lu)\n")
X(UNSET, "未设置", "未設定", "None", "未設定", "없음", "Aucun", "Nicht belegt", "Sin asignar",
  "Chưa đặt")
X(ST_HK_FAILED,
  "（注册失败：可能已被其他程序占用）", "（註冊失敗：可能已被其他程式佔用）",
  " (failed: another app may be using it)", "（登録失敗：他のアプリが使用中かもしれません）",
  " (등록 실패: 다른 앱이 사용 중일 수 있음)", " (échec : peut-être pris par une autre appli)",
  " (fehlgeschlagen: evtl. von anderer App belegt)", " (falló: puede que lo use otra app)",
  " (lỗi: có thể bị ứng dụng khác chiếm)")
X(ST_BACKEND,
  "截屏方式", "截圖方式", "Capture mode", "キャプチャ方式", "캡처 방식", "Mode capture", "Aufnahmemodus",
  "Modo de captura",
  "Chế độ chụp")
X(ST_DXGI,
  "DXGI 显卡直读", "DXGI 顯示卡直讀", "DXGI (GPU)", "DXGI（GPU 直接取得）", "DXGI (GPU)", "DXGI (GPU)",
  "DXGI (GPU)", "DXGI (GPU)",
  "DXGI (đọc trực tiếp GPU)")
X(ST_DXGI_STARTING,
  "DXGI 初始化中", "DXGI 初始化中", "DXGI starting", "DXGI 初期化中", "DXGI 초기화 중", "DXGI démarre",
  "DXGI startet", "Iniciando DXGI",
  "Đang khởi tạo DXGI")
X(ST_PINS, "贴图数量", "貼圖數量", "Pins", "ピンの数", "고정 이미지 수", "Épingles", "Pins", "Fijadas",
  "Số ảnh ghim")
X(ST_LAST,
  "上次截图", "上次截圖", "Last capture", "前回", "마지막 캡처", "Dernière fois", "Letzte Aufnahme",
  "Última captura",
  "Lần chụp cuối")
/* "<1> 12.3 <2> 4.5 <3> 6.7 <4>" */
X(ST_LAST_1,
  "热键到画面出现 ", "快速鍵到畫面出現 ", "key to screen ", "キーから表示まで ", "키 입력부터 표시까지 ",
  "de la touche à l'écran ", "Taste bis Bild ", "de tecla a pantalla ",
  "từ phím tắt đến hiển thị ")
X(ST_LAST_2, " ms（抓屏 ", " ms（擷取 ", " ms (grab ", " ms（取得 ", " ms (캡처 ", " ms (capture ", " ms (Erfassen ",
  " ms (captura ",
  " ms (chụp ")
X(ST_LAST_3, "，绘制 ", "，繪製 ", ", draw ", "、描画 ", ", 그리기 ", ", dessin ", ", Zeichnen ", ", dibujo ",
  ", vẽ ")
X(ST_LAST_4, "）\n", "）\n", ")\n", "）\n", ")\n", ")\n", ")\n", ")\n",
  ")\n")
/* tray icon tooltip */
X(TRAY_CAPTURE,
  "\n截屏 %s", "\n截圖 %s", "\nCapture %s", "\nキャプチャ %s", "\n캡처 %s", "\nCapturer %s", "\nAufnehmen %s",
  "\nCapturar %s",
  "\nChụp ảnh %s")
X(TRAY_PIN,
  "\n贴图 %s", "\n貼圖 %s", "\nPin %s", "\nピン留め %s", "\n고정 %s", "\nÉpingler %s", "\nAnheften %s",
  "\nFijar %s",
  "\nGhim ảnh %s")
X(TRAY_TRANSLATE,
  "\n翻译 %s", "\n翻譯 %s", "\nTranslate %s", "\n翻訳 %s", "\n번역 %s", "\nTraduire %s", "\nÜbersetzen %s", "\nTraducir %s", "\nDịch nhanh %s")
X(TRAY_RECORD,
  "\n录屏 %s", "\n錄影 %s", "\nRecord %s", "\n録画 %s", "\n녹화 %s", "\nEnregistrer %s", "\nAufnehmen %s", "\nGrabar %s", "\nQuay màn hình %s")
X(TRAY_DICT,
  "\n词典 %s", "\n詞典 %s", "\nDictionary %s", "\n辞書 %s", "\n사전 %s", "\nDictionnaire %s", "\nWörterbuch %s", "\nDiccionario %s", "\nTừ điển %s")
X(UPD_BALLOON_TITLE,
  "sniplite 有新版本", "sniplite 有新版本", "sniplite update", "sniplite の新バージョン", "sniplite 새 버전",
  "Mise à jour de sniplite", "sniplite-Update", "Actualización de sniplite",
  "sniplite có bản cập nhật mới")
X(UPD_BALLOON_TEXT,
  "%s 已发布，点这里更新。", "%s 已發布，點這裡更新。", "%s is out. Click to update.",
  "%s が公開されました。クリックで更新できます。", "%s 출시. 클릭하여 업데이트하세요.",
  "%s est disponible. Cliquez pour mettre à jour.", "%s ist da. Zum Aktualisieren klicken.",
  "%s disponible. Haz clic para actualizar.",
  "Đã có %s. Nhấn vào đây để cập nhật.")
X(CAP_FAILED,
  "截屏失败\n", "截圖失敗\n", "Capture failed\n", "キャプチャに失敗しました\n", "캡처 실패\n",
  "Échec de la capture\n", "Aufnahme fehlgeschlagen\n", "Error al capturar\n",
  "Chụp màn hình thất bại\n")
X(CAP_OUTSIDE,
  "区域不在屏幕范围内\n", "區域不在螢幕範圍內\n", "The area is off screen\n", "範囲が画面の外です\n",
  "영역이 화면 밖입니다\n", "Zone hors de l'écran\n", "Bereich liegt außerhalb des Bildschirms\n",
  "Zona fuera de la pantalla\n",
  "Vùng chọn nằm ngoài màn hình\n")
X(NO_MEMORY,
  "内存不足\n", "記憶體不足\n", "Out of memory\n", "メモリ不足\n", "메모리 부족\n", "Mémoire insuffisante\n",
  "Zu wenig Speicher\n", "Memoria insuficiente\n",
  "Không đủ bộ nhớ\n")
/* "<1> 4.5 <2>" */
X(CAP_DONE_1,
  "已截取 %d×%d（抓屏 ", "已截圖 %d×%d（擷取 ", "Captured %d×%d (grab ", "%d×%d をキャプチャしました（取得 ",
  "%d×%d 캡처됨 (캡처 ", "Capturé %d×%d (capture ", "%d×%d aufgenommen (Erfassen ", "Capturado %d×%d (captura ",
  "Đã chụp %d×%d (lấy ảnh ")
X(CAP_DONE_2, " ms）\n", " ms）\n", " ms)\n", " ms）\n", " ms)\n", " ms)\n", " ms)\n", " ms)\n",
  " ms)\n")
X(SAVED,
  "已保存：%s\n", "已儲存：%s\n", "Saved: %s\n", "保存しました：%s\n", "저장됨: %s\n", "Enregistré : %s\n",
  "Gespeichert: %s\n", "Guardado: %s\n",
  "Đã lưu: %s\n")
X(SAVE_FAILED,
  "保存失败：%s\n", "儲存失敗：%s\n", "Save failed: %s\n", "保存に失敗しました：%s\n", "저장 실패: %s\n",
  "Échec de l'enregistrement : %s\n", "Speichern fehlgeschlagen: %s\n", "Error al guardar: %s\n",
  "Lưu thất bại: %s\n")
X(COPIED,
  "已复制到剪贴板\n", "已複製到剪貼簿\n", "Copied to the clipboard\n", "クリップボードにコピーしました\n",
  "클립보드에 복사됨\n", "Copié dans le presse-papiers\n", "In die Zwischenablage kopiert\n",
  "Copiado al portapapeles\n",
  "Đã sao chép vào bộ nhớ tạm\n")
X(COPY_FAILED,
  "复制到剪贴板失败\n", "複製到剪貼簿失敗\n", "Copy to the clipboard failed\n",
  "クリップボードへのコピーに失敗しました\n", "클립보드 복사 실패\n", "Échec de la copie\n",
  "Kopieren fehlgeschlagen\n", "Error al copiar\n",
  "Sao chép vào bộ nhớ tạm thất bại\n")
X(PINNED,
  "已贴到屏幕\n", "已貼到螢幕\n", "Pinned to the screen\n", "画面にピン留めしました\n", "화면에 고정됨\n",
  "Épinglé à l'écran\n", "Angeheftet\n", "Fijado en pantalla\n",
  "Đã ghim lên màn hình\n")
X(PIN_FAILED,
  "贴图失败\n", "貼圖失敗\n", "Pin failed\n", "ピン留めに失敗しました\n", "고정 실패\n",
  "Échec de l'épinglage\n", "Anheften fehlgeschlagen\n", "Error al fijar\n",
  "Ghim thất bại\n")
X(CAPTURING,
  "正在截图中\n", "正在截圖\n", "A capture is in progress\n", "キャプチャ中です\n", "캡처 중입니다\n",
  "Capture en cours\n", "Eine Aufnahme läuft bereits\n", "Captura en curso\n",
  "Đang trong chế độ chụp ảnh\n")
X(ERR_NEED_RECT,
  "--out / --clip / --pin 需要和 --rect 或 --full 一起用\n",
  "--out / --clip / --pin 需要和 --rect 或 --full 一起用\n",
  "--out / --clip / --pin need --rect or --full\n", "--out / --clip / --pin には --rect か --full が必要です\n",
  "--out / --clip / --pin은 --rect 또는 --full과 함께 써야 합니다\n",
  "--out / --clip / --pin exigent --rect ou --full\n", "--out / --clip / --pin brauchen --rect oder --full\n",
  "--out / --clip / --pin requieren --rect o --full\n",
  "--out / --clip / --pin cần dùng kèm --rect hoặc --full\n")
X(CAP_CANNOT,
  "无法开始截图\n", "無法開始截圖\n", "Cannot start a capture\n", "キャプチャを開始できません\n",
  "캡처를 시작할 수 없습니다\n", "Impossible de lancer la capture\n", "Aufnahme lässt sich nicht starten\n",
  "No se puede iniciar la captura\n",
  "Không thể bắt đầu chụp ảnh\n")
X(ERR_RECT,
  "--rect 的格式是 X,Y,宽,高，例如 --rect 0,0,800,600\n", "--rect 的格式是 X,Y,寬,高，例如 --rect 0,0,800,600\n",
  "--rect takes X,Y,width,height, e.g. --rect 0,0,800,600\n",
  "--rect の形式は X,Y,幅,高さ です（例：--rect 0,0,800,600）\n",
  "--rect 형식은 X,Y,너비,높이입니다 (예: --rect 0,0,800,600)\n",
  "--rect attend X,Y,largeur,hauteur, ex. --rect 0,0,800,600\n",
  "--rect erwartet X,Y,Breite,Höhe, z. B. --rect 0,0,800,600\n",
  "--rect usa X,Y,ancho,alto, p. ej. --rect 0,0,800,600\n",
  "Định dạng --rect là X,Y,rộng,cao, ví dụ --rect 0,0,800,600\n")
X(ERR_READ_IMAGE,
  "无法读取图片：%s\n", "無法讀取圖片：%s\n", "Cannot read the image: %s\n", "画像を読み込めません：%s\n",
  "이미지를 읽을 수 없습니다: %s\n", "Image illisible : %s\n", "Bild nicht lesbar: %s\n",
  "No se puede leer la imagen: %s\n",
  "Không thể đọc ảnh: %s\n")
X(CLIP_EMPTY,
  "剪贴板里没有图片或文字\n", "剪貼簿裡沒有圖片或文字\n", "No image or text in the clipboard\n",
  "クリップボードに画像もテキストもありません\n", "클립보드에 이미지나 텍스트가 없습니다\n",
  "Ni image ni texte dans le presse-papiers\n", "Kein Bild oder Text in der Zwischenablage\n",
  "No hay imagen ni texto en el portapapeles\n",
  "Bộ nhớ tạm không có ảnh hoặc văn bản\n")
/* the same while text is not pinned (G_PIN_TEXT off) */
X(CLIP_NO_IMAGE,
  "剪贴板里没有图片\n", "剪貼簿裡沒有圖片\n", "No image in the clipboard\n", "クリップボードに画像がありません\n",
  "클립보드에 이미지가 없습니다\n", "Aucune image dans le presse-papiers\n", "Kein Bild in der Zwischenablage\n",
  "No hay ninguna imagen en el portapapeles\n",
  "Bộ nhớ tạm không có ảnh\n")
X(CLIP_FAILED,
  "读取剪贴板失败\n", "讀取剪貼簿失敗\n", "Cannot read the clipboard\n", "クリップボードを読み取れません\n",
  "클립보드를 읽을 수 없습니다\n", "Presse-papiers illisible\n", "Zwischenablage nicht lesbar\n",
  "No se puede leer el portapapeles\n",
  "Không thể đọc bộ nhớ tạm\n")
X(PIN_DONE,
  "已贴图 %d×%d\n", "已貼圖 %d×%d\n", "Pinned %d×%d\n", "%d×%d をピン留めしました\n", "%d×%d 고정됨\n",
  "Épinglé %d×%d\n", "%d×%d angeheftet\n", "Fijado %d×%d\n",
  "Đã ghim %d×%d\n")
X(QUIT_DONE,
  "sniplite 已退出\n", "sniplite 已結束\n", "sniplite has quit\n", "sniplite を終了しました\n",
  "sniplite 종료됨\n", "sniplite est fermé\n", "sniplite beendet\n", "sniplite se ha cerrado\n",
  "Đã thoát sniplite\n")
X(ERR_SETTINGS,
  "无法打开首选项\n", "無法開啟偏好設定\n", "Cannot open Settings\n", "設定を開けません\n",
  "설정을 열 수 없습니다\n", "Impossible d'ouvrir les préférences\n", "Einstellungen lassen sich nicht öffnen\n",
  "No se pueden abrir los ajustes\n",
  "Không thể mở Cài đặt\n")
X(ERR_UNKNOWN_CMD,
  "不认识的命令：%s（用 sniplite help 查看用法）\n", "未知的指令：%s（用 sniplite help 查看用法）\n",
  "Unknown command: %s (see sniplite help)\n", "不明なコマンド：%s（使い方は sniplite help）\n",
  "알 수 없는 명령: %s (sniplite help 참고)\n", "Commande inconnue : %s (voir sniplite help)\n",
  "Unbekannter Befehl: %s (siehe sniplite help)\n", "Comando desconocido: %s (ver sniplite help)\n",
  "Lệnh không hợp lệ: %s (xem sniplite help)\n")

/* ---- tray menu ---- */
X(M_CAPTURE, "截屏", "截圖", "Capture", "キャプチャ", "캡처", "Capturer", "Aufnehmen", "Capturar",
  "Chụp màn hình")
X(M_RECORD, "录屏", "錄影", "Screen record", "画面録画", "화면 녹화",
  "Enregistrer l'écran", "Bildschirm aufnehmen", "Grabar pantalla",
  "Quay màn hình")
X(M_PIN, "贴图", "貼圖", "Pin", "ピン留め", "고정", "Épingler", "Anheften", "Fijar",
  "Ghim bộ nhớ tạm")
X(M_TRANSLATE,
  "翻译文本", "翻譯文字", "Translate text", "テキストを翻訳", "텍스트 번역", "Traduire du texte", "Text übersetzen", "Traducir texto", "Dịch văn bản")
X(M_DICT,
  "离线词典", "離線詞典", "Dictionary", "辞書", "사전", "Dictionnaire", "Wörterbuch", "Diccionario", "Từ điển")
X(M_MOUSE_MODE,
  "划词翻译图标", "劃詞翻譯圖示", "Mouse selection icon", "マウス選択アイコン", "마우스 선택 아이콘", "Icône de sélection", "Mausauswahl-Symbol", "Icono al seleccionar", "Dịch khi bôi đen chuột")
X(M_SHOW_PINS,
  "显示所有贴图", "顯示所有貼圖", "Show all pins", "すべてのピンを表示", "고정 이미지 모두 표시",
  "Afficher les épingles", "Alle Pins einblenden", "Mostrar las fijadas",
  "Hiện tất cả ảnh ghim")
X(M_HIDE_PINS,
  "隐藏所有贴图", "隱藏所有貼圖", "Hide all pins", "すべてのピンを隠す", "고정 이미지 모두 숨기기",
  "Masquer les épingles", "Alle Pins ausblenden", "Ocultar las fijadas",
  "Ẩn tất cả ảnh ghim")
X(M_CLOSE_PINS,
  "关闭所有贴图", "關閉所有貼圖", "Close all pins", "すべてのピンを閉じる", "고정 이미지 모두 닫기",
  "Fermer les épingles", "Alle Pins schließen", "Cerrar las fijadas",
  "Đóng tất cả ảnh ghim")
X(M_SETTINGS, "首选项...", "偏好設定...", "Settings...", "設定...", "설정...", "Préférences...",
  "Einstellungen...", "Ajustes...",
  "Cài đặt...")
X(M_HELP, "帮助", "說明", "Help", "ヘルプ", "도움말", "Aide", "Hilfe", "Ayuda",
  "Phím tắt")
X(M_UPDATE,
  "检查更新", "檢查更新", "Check for updates", "更新を確認", "업데이트 확인", "Rechercher des mises à jour",
  "Nach Updates suchen", "Buscar actualizaciones",
  "Kiểm tra cập nhật")
X(M_ABOUT,
  "关于 sniplite", "關於 sniplite", "About sniplite", "sniplite について", "sniplite 정보",
  "À propos de sniplite", "Über sniplite", "Acerca de sniplite",
  "Giới thiệu sniplite")
X(M_EXIT, "退出", "結束", "Quit", "終了", "종료", "Quitter", "Beenden", "Salir",
  "Thoát")
X(TAGLINE,
  "轻量、快速的截图与贴图工具", "輕量、快速的截圖與貼圖工具", "A light, fast screenshot and pin tool",
  "軽くて速いスクリーンショット＆ピン留めツール", "가볍고 빠른 화면 캡처, 고정 도구",
  "Captures et épingles, légères et rapides", "Schlank und schnell: Screenshots und Pins",
  "Capturar y fijar, rápido y ligero",
  "Công cụ chụp ảnh, ghim và dịch nhanh siêu nhẹ")
X(HK_WARN_1,
  "有热键注册失败，可能已被其他程序（比如 Snipaste）占用：\n\n",
  "有快速鍵註冊失敗，可能已被其他程式（例如 Snipaste）佔用：\n\n",
  "Some hotkeys could not be registered. Another app (Snipaste, say) may be using them:\n\n",
  "登録できないホットキーがあります。他のアプリ（Snipaste など）が使用中かもしれません：\n\n",
  "일부 단축키를 등록하지 못했습니다. 다른 앱(예: Snipaste)이 사용 중일 수 있습니다:\n\n",
  "Raccourcis indisponibles, peut-être pris par une autre appli (Snipaste, par exemple) :\n\n",
  "Einige Tastenkürzel sind schon belegt, evtl. von einer anderen App (etwa Snipaste):\n\n",
  "No se pudieron registrar algunos atajos. Puede que otra app (como Snipaste) los use:\n\n",
  "Một số phím tắt không đăng ký được, có thể đang bị phần mềm khác (như Snipaste, QTranslate) chiếm dụng:\n\n")
X(HK_WARN_2,
  "\n可以在托盘图标的首选项里换一个。", "\n可以在系統匣圖示的偏好設定裡換一個。",
  "\nChange them in Settings, from the tray icon.", "\nトレイアイコンの設定から変更できます。",
  "\n트레이 아이콘의 설정에서 바꿀 수 있습니다.",
  "\nChangez-les dans les préférences, depuis l'icône de la zone de notification.",
  "\nÄndern lassen sie sich in den Einstellungen über das Tray-Symbol.",
  "\nCámbialos en los ajustes, desde el icono de la bandeja.",
  "\nBạn có thể đổi phím tắt trong Cài đặt từ biểu tượng khay hệ thống.")

/* ---- preferences (settings.c, sniplite.rc) ---- */
X(SETTINGS_TITLE,
  "sniplite 首选项", "sniplite 偏好設定", "sniplite Settings", "sniplite 設定", "sniplite 설정",
  "Préférences de sniplite", "sniplite-Einstellungen", "Ajustes de sniplite",
  "Cài đặt sniplite")
X(SHORTCUTS_TITLE,
  "sniplite 快捷键", "sniplite 快速鍵", "sniplite Shortcuts", "sniplite ショートカット", "sniplite 단축키",
  "Raccourcis de sniplite", "sniplite-Tastenkürzel", "Atajos de sniplite",
  "Phím tắt sniplite")
/* the tabs, in the order of PG_* */
X(TAB_GENERAL, "常规", "一般", "General", "全般", "일반", "Général", "Allgemein", "General",
  "Chung")
X(TAB_CAPTURE, "截屏", "截圖", "Capture", "キャプチャ", "캡처", "Capture", "Aufnahme", "Captura",
  "Chụp ảnh")
X(TAB_RECORD, "录屏", "錄影", "Record", "録画", "녹화", "Vidéo", "Video", "Grabar",
  "Quay phim")
X(TAB_HOTKEYS, "控制", "快速鍵", "Hotkeys", "ホットキー", "단축키", "Raccourcis", "Tasten", "Atajos",
  "Phím tắt")
X(TAB_TRANSLATE,
  "翻译", "翻譯", "Translate", "翻訳", "번역", "Traduction", "Übersetzen", "Traducir", "Dịch thuật")
X(TAB_DICT,
  "词典", "詞典", "Dictionary", "辞書", "사전", "Dictionnaire", "Wörterbuch", "Diccionario", "Từ điển")
X(TAB_UPDATE, "更新", "更新", "Update", "更新", "업데이트", "Mise à jour", "Update", "Actualización",
  "Cập nhật")
X(TAB_OCR, "文字识别", "文字辨識", "OCR", "OCR", "OCR", "OCR", "OCR", "OCR",
  "OCR")
X(TAB_ABOUT, "关于", "關於", "About", "情報", "정보", "À propos", "Info", "Acerca de",
  "Giới thiệu")
X(G_AUTOSTART,
  "开机启动", "開機啟動", "Start with Windows", "Windows 起動時に実行", "Windows 시작 시 실행",
  "Lancer au démarrage", "Mit Windows starten", "Iniciar con Windows",
  "Khởi động cùng Windows")
X(G_TRAY,
  "显示托盘图标", "顯示系統匣圖示", "Show the tray icon", "トレイアイコンを表示", "트레이 아이콘 표시",
  "Icône dans la zone de notification", "Tray-Symbol anzeigen", "Mostrar el icono de la bandeja",
  "Hiện biểu tượng ở khay hệ thống")
X(G_TRAY_HIDDEN,
  "托盘图标已隐藏 打开首选项的方法：\n\t1- 再次运行sniplite.exe\n\t2- 贴图时 右键菜单打开首选项",
  "系統匣圖示已隱藏 開啟偏好設定的方法：\n\t1- 再次執行sniplite.exe\n\t2- 貼圖時 右鍵選單開啟偏好設定",
  "The tray icon is hidden. To open Settings:\n\t1- Start sniplite.exe again\n\t2- Right-click a pin and choose Settings",
  "トレイアイコンを非表示にしました。設定を開く方法：\n\t1- sniplite.exe をもう一度起動する\n\t2- ピン留めを右クリックして設定を開く",
  "트레이 아이콘을 숨겼습니다. 설정을 여는 방법:\n\t1- sniplite.exe를 다시 실행\n\t2- 고정 이미지를 마우스 오른쪽 버튼으로 클릭하고 설정 선택",
  "L'icône est masquée. Pour ouvrir les préférences :\n\t1- Relancez sniplite.exe\n\t2- Clic droit sur une épingle, puis Préférences",
  "Das Tray-Symbol ist ausgeblendet. So öffnen Sie die Einstellungen:\n\t1- sniplite.exe erneut starten\n\t2- Rechtsklick auf einen Pin, dann Einstellungen",
  "El icono está oculto. Para abrir los ajustes:\n\t1- Vuelve a iniciar sniplite.exe\n\t2- Clic derecho en una imagen fijada y elige Ajustes",
  "Biểu tượng khay hệ thống đã bị ẩn. Để mở Cài đặt:\n\t1- Chạy lại sniplite.exe\n\t2- Nhấn chuột phải vào ảnh ghim và chọn Cài đặt")
X(G_PIN_TOP,
  "贴图置顶", "貼圖置頂", "Keep pins on top", "ピンを常に手前に表示", "고정 이미지를 항상 위에",
  "Épingles toujours au premier plan", "Pins immer im Vordergrund", "Imágenes fijadas siempre visibles",
  "Luôn giữ ảnh ghim ở trên cùng")
X(G_PIN_TEXT,
  "剪贴板文字贴图", "剪貼簿文字貼圖", "Pin clipboard text", "クリップボードのテキストをピン留めする",
  "클립보드의 텍스트 고정", "Épingler le texte du presse-papiers", "Text aus der Zwischenablage anheften",
  "Fijar el texto del portapapeles",
  "Cho phép ghim văn bản từ bộ nhớ tạm")
X(G_LANG, "语言:", "語言:", "Language:", "言語:", "언어:", "Langue :", "Sprache:", "Idioma:",
  "Ngôn ngữ:")
X(G_LANG_AUTO, "自动（%s）", "自動（%s）", "Auto (%s)", "自動（%s）", "자동 (%s)", "Auto (%s)", "Automatisch (%s)",
  "Automático (%s)",
  "Tự động (%s)")
X(G_THEME, "工具栏主题:", "工具列主題:", "Toolbar theme:", "ツールバーのテーマ:", "도구 모음 테마:", "Thème de la barre :",
  "Design der Leiste:", "Tema de la barra:",
  "Giao diện thanh công cụ:")
X(G_THEME_AUTO, "跟随系统", "跟隨系統", "Same as Windows", "Windows に合わせる", "Windows 설정 따름", "Comme Windows",
  "Wie Windows", "Como Windows",
  "Theo Windows")
X(G_THEME_LIGHT, "浅色", "淺色", "Light", "ライト", "밝게", "Clair", "Hell", "Claro",
  "Sáng")
X(G_THEME_DARK, "深色", "深色", "Dark", "ダーク", "어둡게", "Sombre", "Dunkel", "Oscuro",
  "Tối")
X(G_INI_GROUP,
  "配置文件存储位置", "設定檔位置", "Settings file", "設定ファイルの場所", "설정 파일 위치",
  "Fichier de réglages", "Einstellungsdatei", "Archivo de ajustes",
  "Vị trí tệp cấu hình")
X(G_PATH, "路径:", "路徑:", "Path:", "パス:", "경로:", "Chemin :", "Pfad:", "Ruta:",
  "Đường dẫn:")
X(G_OPEN_DIR,
  "打开所在文件夹", "開啟資料夾", "Open folder", "フォルダーを開く", "폴더 열기", "Ouvrir le dossier",
  "Ordner öffnen", "Abrir carpeta",
  "Mở thư mục chứa")
X(G_OPEN_INI, "打开", "開啟", "Open", "開く", "열기", "Ouvrir", "Öffnen", "Abrir",
  "Mở tệp")
X(DEFAULTS, "恢复默认", "還原預設值", "Reset", "既定に戻す", "기본값 복원", "Réinitialiser", "Zurücksetzen",
  "Restablecer",
  "Khôi phục mặc định")
X(C_MODE, "截屏方式:", "截圖方式:", "Mode:", "方式:", "방식:", "Mode :", "Modus:", "Modo:",
  "Chế độ chụp:")
X(C_DXGI, "极速（DXGI）", "極速（DXGI）", "Fast (DXGI)", "高速（DXGI）", "고속 (DXGI)", "Rapide (DXGI)",
  "Schnell (DXGI)", "Rápido (DXGI)",
  "Siêu nhanh (DXGI)")
X(C_GDI, "省内存（GDI）", "省記憶體（GDI）", "Low memory (GDI)", "省メモリ（GDI）", "메모리 절약 (GDI)",
  "Économe (GDI)", "Sparsam (GDI)", "Ligero (GDI)",
  "Tiết kiệm RAM (GDI)")
/* the tooltips of the two ways to capture */
X(C_DXGI_TIP,
  "直接读取显卡画面，常驻约 50 MB 驱动内存。", "直接讀取顯示卡畫面，驅動程式約佔 50 MB 記憶體。",
  "Reads the screen from the GPU and keeps about 50 MB of driver memory.",
  "GPU から画面を直接取得します。ドライバーが常時約 50 MB を使います。",
  "GPU에서 화면을 직접 읽으며 드라이버가 약 50MB를 계속 씁니다.",
  "Lit l'écran depuis le GPU, le pilote occupe environ 50 Mo.",
  "Liest das Bild von der GPU und belegt dauerhaft etwa 50 MB Treiberspeicher.",
  "Lee la pantalla desde la GPU y ocupa unos 50 MB de memoria del controlador.",
  "Đọc ảnh trực tiếp từ GPU, chiếm khoảng 50 MB bộ nhớ trình điều khiển.")
X(C_GDI_TIP,
  "不占额外内存，多屏高分辨率时会慢一些。", "不佔額外記憶體，多螢幕高解析度時會慢一些。",
  "Keeps no extra memory, but is a little slower on big screens.",
  "追加メモリは使いませんが、高解像度のマルチモニターでは少し遅くなります。",
  "추가 메모리는 없지만 고해상도 다중 모니터에서는 조금 느립니다.",
  "Aucune mémoire en plus, mais un peu plus lent sur de grands écrans.",
  "Kein zusätzlicher Speicher, aber auf großen Bildschirmen etwas langsamer.",
  "Sin memoria extra, pero algo más lento en pantallas grandes.",
  "Không tốn thêm RAM, nhưng hơi chậm hơn trên màn hình lớn / đa màn hình.")
/* what a capture offers under the mouse, in the order of DETECT_* */
X(C_DETECT, "自动识别:", "自動辨識:", "Detect:", "自動検出:", "자동 감지:", "Détection :", "Erkennung:", "Detección:",
  "Tự nhận diện:")
X(C_DETECT_CONTROLS,
  "窗口和控件", "視窗和控制項", "Windows and controls", "ウィンドウとコントロール", "창과 컨트롤",
  "Fenêtres et contrôles", "Fenster und Steuerelemente", "Ventanas y controles",
  "Cửa sổ và điều khiển")
X(C_DETECT_WINDOWS, "仅窗口", "僅視窗", "Windows only", "ウィンドウのみ", "창만", "Fenêtres seulement", "Nur Fenster",
  "Solo ventanas",
  "Chỉ cửa sổ")
X(C_DETECT_ELEMENTS,
  "窗口和界面元素", "視窗和介面元素", "Windows and UI elements", "ウィンドウと UI 要素", "창과 UI 요소",
  "Fenêtres et éléments d'interface", "Fenster und Oberflächenelemente", "Ventanas y elementos de interfaz",
  "Cửa sổ và thành phần giao diện")
X(C_EXIT_ASK,
  "退出截屏时提示", "結束截圖時提示", "Ask before leaving a capture", "キャプチャ終了時に確認する", "캡처를 종료할 때 확인",
  "Demander avant de quitter une capture", "Vor dem Verlassen einer Aufnahme fragen",
  "Preguntar antes de salir de una captura",
  "Hỏi xác nhận trước khi hủy ảnh đang chụp")
X(C_SAVE_DIR,
  "默认保存位置", "預設儲存位置", "Default save location", "既定の保存先", "기본 저장 위치",
  "Dossier d'enregistrement par défaut", "Standardspeicherort", "Carpeta de guardado predeterminada",
  "Thư mục lưu mặc định")
X(C_CHANGE, "更改…", "變更…", "Change…", "変更…", "변경…", "Changer…", "Ändern…", "Cambiar…",
  "Thay đổi…")
X(C_NAME, "文件名格式:", "檔案名稱格式:", "File name format:", "ファイル名の形式:", "파일 이름 형식:", "Format du nom :",
  "Dateinamenformat:", "Formato del nombre:",
  "Định dạng tên tệp:")
X(C_ALSO_SAVE,
  "截图时同时保存文件", "截圖時同時儲存檔案", "Also save each capture as a file", "キャプチャ時にファイルにも保存する",
  "캡처할 때 파일로도 저장", "Enregistrer aussi chaque capture dans un fichier",
  "Aufnahmen zusätzlich als Datei speichern", "Guardar también cada captura en un archivo",
  "Tự động lưu thành tệp mỗi khi sao chép/ghim ảnh")
/* the question itself (main.c): its text, its box, its button */
X(LEAVE_ASK,
  "确认退出本次截屏？", "確定要結束這次截圖嗎？", "Leave this capture?", "このキャプチャを終了しますか？", "이 캡처를 종료할까요?",
  "Quitter cette capture ?", "Diese Aufnahme verlassen?", "¿Salir de esta captura?",
  "Hủy lần chụp này?")
X(LEAVE_KEEP, "退出时提示", "結束時提示", "Ask when leaving", "終了時に確認する", "종료할 때 확인", "Demander en quittant",
  "Beim Verlassen fragen", "Preguntar al salir",
  "Hỏi khi thoát")
X(LEAVE_YES, "退出", "結束", "Leave", "終了", "종료", "Quitter", "Verlassen", "Salir",
  "Hủy chụp")
X(H_CAPTURE, "截屏:", "截圖:", "Capture:", "キャプチャ:", "캡처:", "Capturer :", "Aufnehmen:", "Capturar:",
  "Chụp màn hình:")
X(H_QUICK, "快速截屏:", "快速截圖:", "Quick capture:", "クイック撮影:", "빠른 캡처:", "Capture rapide :", "Schnellaufnahme:",
  "Captura rápida:",
  "Chụp nhanh lưu tệp:")
X(H_PIN, "贴图:", "貼圖:", "Pin:", "ピン留め:", "고정:", "Épingler :", "Anheften:", "Fijar:",
  "Ghim bộ nhớ tạm:")
X(H_TOGGLE,
  "隐藏/显示所有贴图:", "隱藏/顯示所有貼圖:", "Hide/show pins:", "ピン表示切替:", "고정 표시/숨김:",
  "Masquer/afficher :", "Pins ein/aus:", "Ocultar/mostrar:",
  "Ẩn/hiện tất cả ghim:")
X(H_OCR, "识别文字:", "辨識文字:", "Read text:", "文字認識:", "텍스트 인식:", "Lire le texte :", "Text erkennen:", "Leer texto:",
  "Nhận diện chữ:")
X(H_OCRCOPY, "复制文字:", "複製文字:", "Copy text:", "文字コピー:", "텍스트 복사:", "Copier le texte :", "Text kopieren:",
  "Copiar texto:",
  "Sao chép chữ:")
X(H_TRANS_POPUP,
  "快速翻译:", "快速翻譯:", "Quick translate:", "クイック翻訳:", "빠른 번역:", "Trad. rapide :", "Schnellübers.:", "Trad. rápida:", "Dịch nhanh:")
X(H_TRANS_WIN,
  "翻译窗口:", "翻譯視窗:", "Translator window:", "翻訳ウィンドウ:", "번역 창:", "Fenêtre trad. :", "Übersetzer:", "Ventana trad.:", "Cửa sổ dịch:")
X(H_RECORD,
  "屏幕录制:", "螢幕錄影:", "Screen record:", "画面録画:", "화면 녹화:", "Enreg. écran :", "Bildschirmaufnahme:", "Grabar pantalla:", "Quay màn hình:")
X(H_DICT,
  "离线词典:", "離線詞典:", "Dictionary:", "辞書:", "사전:", "Dictionnaire :", "Wörterbuch:", "Diccionario:", "Tra từ điển:")
X(H_HINT,
  "单击输入框后按下新的快捷键，Backspace 清除。", "點一下輸入框後按下新的快速鍵，Backspace 清除。",
  "Click a field, then press the new keys. Backspace clears it.",
  "入力欄をクリックして新しいキーを押します。Backspace で解除。",
  "입력란을 클릭하고 새 단축키를 누르세요. Backspace로 지웁니다.",
  "Cliquez sur un champ, puis tapez le raccourci. Retour arrière l'efface.",
  "Feld anklicken, dann die neuen Tasten drücken. Die Rücktaste löscht.",
  "Haz clic en un campo y pulsa las teclas. Retroceso lo borra.",
  "Nhấn vào ô rồi bấm tổ hợp phím mới. Nhấn Backspace để xóa.")
X(H_FULLSCREEN,
  "全屏程序（如游戏）在前台时让出快捷键", "全螢幕程式（如遊戲）在前景時讓出快速鍵", "Leave the hotkeys to full-screen apps (like games)",
  "全画面のアプリ（ゲームなど）にホットキーを譲る", "전체 화면 앱(게임 등)에 단축키 양보",
  "Laisser les raccourcis aux applis plein écran (jeux…)", "Vollbild-Apps (z. B. Spielen) die Tastenkürzel überlassen",
  "Ceder los atajos en pantalla completa (juegos, etc.)",
  "Tạm nhường phím tắt cho ứng dụng toàn màn hình (như game)")
X(H_APPS,
  "让出快捷键的程序:", "讓出快速鍵的程式:", "Leave the hotkeys to:", "ホットキーを譲るアプリ:", "단축키를 양보할 앱:",
  "Laisser les raccourcis à :", "Tastenkürzel überlassen:", "Ceder los atajos a:",
  "Ứng dụng nhường phím tắt:")
X(H_APPS_BTN, "管理", "管理", "Manage", "管理", "관리", "Gérer", "Verwalten", "Gestionar",
  "Quản lý")
/* the window that lists them, and the one that takes them as text */
X(APPS_TITLE,
  "让出快捷键的程序", "讓出快速鍵的程式", "Apps the hotkeys are left to", "ホットキーを譲るアプリ",
  "단축키를 양보할 앱", "Applis auxquelles laisser les raccourcis", "Apps, denen die Tastenkürzel überlassen werden",
  "Apps a las que ceder los atajos",
  "Ứng dụng nhường phím tắt")
X(APPS_NEW, "新建(&N)", "新增(&N)", "&New", "新規(&N)", "새로 만들기(&N)", "&Nouveau", "&Neu", "&Nuevo",
  "Thêm mới(&N)")
X(APPS_EDIT, "编辑(&E)", "編輯(&E)", "&Edit", "編集(&E)", "편집(&E)", "&Modifier", "&Bearbeiten", "&Editar",
  "Sửa(&E)")
X(APPS_BROWSE, "浏览(&B)…", "瀏覽(&B)…", "&Browse…", "参照(&B)…", "찾아보기(&B)…", "Pa&rcourir…", "Durc&hsuchen…",
  "E&xaminar…",
  "Duyệt(&B)…")
X(APPS_DELETE, "删除(&D)", "刪除(&D)", "&Delete", "削除(&D)", "삭제(&D)", "&Supprimer", "&Löschen", "E&liminar",
  "Xóa(&D)")
X(APPS_TEXT, "编辑文本(&T)…", "編輯文字(&T)…", "Edit &text…", "テキストを編集(&T)…", "텍스트 편집(&T)…",
  "Modifier le &texte…", "&Text bearbeiten…", "Editar &texto…",
  "Sửa dạng chữ(&T)…")
X(APPS_TEXT_LABEL,
  "程序的文件名，用 | 隔开:", "程式的檔案名稱，以 | 隔開:", "File names of the apps, with | between them:",
  "アプリのファイル名（| で区切る）:", "앱 파일 이름 (|로 구분):", "Noms de fichier des applis, séparés par | :",
  "Dateinamen der Apps, getrennt durch |:", "Nombres de archivo de las apps, separados por |:",
  "Tên tệp thực thi của ứng dụng, ngăn cách bởi dấu |:")
X(APPS_FILTER, "程序 (*.exe)", "程式 (*.exe)", "Programs (*.exe)", "プログラム (*.exe)", "프로그램 (*.exe)",
  "Programmes (*.exe)", "Programme (*.exe)", "Programas (*.exe)",
  "Chương trình (*.exe)")
X(H_BUILTIN, "内置快捷键", "內建快速鍵", "Shortcuts", "ショートカット", "단축키 목록", "Aide-mémoire",
  "Tastenkürzel", "Ver atajos",
  "Phím tắt có sẵn")
X(OK_BTN, "确定", "確定", "OK", "OK", "확인", "OK", "OK", "Aceptar",
  "Đồng ý")
X(U_VERSION,
  "当前版本：%s", "目前版本：%s", "Version %s", "現在のバージョン：%s", "현재 버전: %s", "Version %s",
  "Version %s", "Versión %s",
  "Phiên bản hiện tại: %s")
X(U_CHECK_BTN, "检查更新", "檢查更新", "Check now", "更新を確認", "지금 확인", "Rechercher", "Jetzt suchen",
  "Buscar",
  "Kiểm tra ngay")
X(U_INSTALL_BTN, "立即更新", "立即更新", "Update now", "今すぐ更新", "지금 업데이트", "Mettre à jour",
  "Aktualisieren", "Actualizar",
  "Cập nhật ngay")
X(U_AUTO,
  "自动检查更新", "自動檢查更新", "Check for updates automatically", "自動で更新を確認", "업데이트 자동 확인",
  "Recherche automatique", "Automatisch nach Updates suchen", "Buscar automáticamente",
  "Tự động kiểm tra cập nhật")
X(U_HINT,
  "只向 GitHub 查询最新版本号，不上传任何数据。", "只向 GitHub 查詢最新版本號，不上傳任何資料。",
  "Only asks GitHub for the latest version. Nothing is uploaded.",
  "GitHub に最新バージョンを問い合わせるだけで、データは送信しません。",
  "GitHub에서 최신 버전만 확인하며 데이터는 보내지 않습니다.",
  "Demande seulement la dernière version à GitHub. Rien n'est envoyé.",
  "Fragt bei GitHub nur die neueste Version ab. Es wird nichts hochgeladen.",
  "Solo consulta en GitHub la última versión. No se envía nada.",
  "Chỉ kiểm tra số phiên bản mới nhất trên GitHub, không tải lên bất kỳ dữ liệu nào.")
X(A_LICENSE,
  "开源许可：MIT License", "開源授權：MIT License", "License: MIT", "ライセンス：MIT License",
  "라이선스: MIT", "Licence : MIT", "Lizenz: MIT", "Licencia: MIT",
  "Giấy phép mã nguồn mở: MIT")
X(A_DONATE_GROUP,
  "请作者喝杯咖啡", "請作者喝杯咖啡", "Buy me a coffee", "コーヒーをおごる", "커피 한 잔 후원",
  "Offrir un café", "Kaffee ausgeben", "Invítame un café", "Donate cafe (Mời cà phê)")
X(A_DONATE_HINT,
  "如果软件对您有帮助，欢迎扫码支持：", "如果軟體對您有幫助，歡迎掃碼支持：",
  "If you find this app helpful, you can scan VietQR to support:",
  "お役に立ちましたら、QRコードで応援をお願いします：", "도움이 되셨다면 QR 코드로 후원해 주세요:",
  "Si l'outil vous est utile, scannez le code QR pour soutenir :",
  "Wenn Ihnen das Tool hilft, können Sie per QR-Code unterstützen:",
  "Si te resulta útil, escanea el código QR para apoyar:",
  "Mời tác giả ly cà phê qua VietQR nếu thấy hữu ích:")
X(A_DONATE_COPY,
  "复制账号", "複製帳號", "Copy account", "口座番号をコピー", "계좌번호 복사",
  "Copier le compte", "Konto kopieren", "Copiar cuenta", "Sao chép STK")
X(A_DONATE_COPIED,
  "已复制账号！", "已複製帳號！", "Account copied!", "コピーしました！", "복사되었습니다!",
  "Copié !", "Kopiert!", "¡Copiado!", "Đã sao chép STK!")
X(HKF_PRESS, "按下快捷键", "按下快速鍵", "Press the keys", "キーを押してください", "단축키를 누르세요",
  "Tapez le raccourci", "Tasten drücken", "Pulsa las teclas",
  "Nhấn tổ hợp phím")
/* the shortcut list: three groups, then what each row does and its keys */
X(SC_G_CAPTURE, "截图", "截圖", "Capture", "キャプチャ", "캡처", "Capture", "Aufnahme", "Captura",
  "Chụp ảnh")
X(SC_G_PIN, "贴图", "貼圖", "Pins", "ピン留め", "고정", "Épingles", "Pins", "Fijadas",
  "Ghim màn hình")
X(SC_G_TRANSLATE,
  "翻译", "翻譯", "Translate", "翻訳", "번역", "Traduction", "Übersetzen", "Traducción", "Dịch thuật")
X(SC_G_TIPS, "小技巧", "小技巧", "Tips", "ヒント", "팁", "Astuces", "Tipps", "Trucos",
  "Mẹo nhỏ")
X(SC_START, "开始截图", "開始截圖", "Start a capture", "キャプチャ開始", "캡처 시작", "Lancer une capture",
  "Aufnahme starten", "Capturar",
  "Bắt đầu chụp ảnh")
X(SC_QUICK,
  "全屏截图并保存", "全螢幕截圖並儲存", "Save the whole screen", "全画面を保存", "전체 화면 저장",
  "Enregistrer tout l'écran", "Ganzen Bildschirm speichern", "Guardar toda la pantalla",
  "Chụp toàn màn hình và lưu ngay")
X(SC_WINDOW,
  "选中整个窗口", "選取整個視窗", "Select a whole window", "ウィンドウ全体を選択", "창 전체 선택",
  "Sélectionner une fenêtre", "Ganzes Fenster wählen", "Seleccionar una ventana",
  "Chọn cả cửa sổ")
X(SC_COPY, "复制", "複製", "Copy", "コピー", "복사", "Copier", "Kopieren", "Copiar",
  "Sao chép")
X(SC_SAVE, "保存", "儲存", "Save", "保存", "저장", "Enregistrer", "Speichern", "Guardar",
  "Lưu tệp")
X(SC_PIN, "贴到屏幕", "貼到螢幕", "Pin to the screen", "画面にピン留め", "화면에 고정", "Épingler à l'écran",
  "Anheften", "Fijar en pantalla",
  "Ghim lên màn hình")
X(SC_OCR, "识别文字", "辨識文字", "Recognize text", "文字を読み取る", "텍스트 인식", "Reconnaître le texte", "Text erkennen",
  "Reconocer texto",
  "Nhận diện chữ (OCR)")
X(SC_LONG, "长截图", "長截圖", "Scrolling capture", "スクロールキャプチャ", "스크롤 캡처", "Capture défilante", "Scrollaufnahme",
  "Captura con desplazamiento",
  "Chụp cuộn trang dài")
X(SC_RECORD, "录屏", "錄影", "Screen record", "画面録画", "화면 녹화", "Enregistrer l'écran", "Bildschirm aufnehmen",
  "Grabar pantalla",
  "Quay màn hình")
X(SC_CANCEL, "退出", "取消", "Cancel", "キャンセル", "취소", "Quitter", "Abbrechen", "Cancelar",
  "Hủy bỏ")
X(SC_UNDO, "撤销", "復原", "Undo", "元に戻す", "실행 취소", "Annuler", "Rückgängig", "Deshacer",
  "Hoàn tác")
X(SC_PIN_CLIP,
  "把剪贴板贴出来", "把剪貼簿貼出來", "Pin the clipboard", "クリップボードをピン留め", "클립보드 내용 고정",
  "Épingler le presse-papiers", "Zwischenablage anheften", "Fijar el portapapeles",
  "Ghim nội dung bộ nhớ tạm")
X(SC_ZOOM, "放大缩小", "縮放", "Zoom", "拡大縮小", "확대/축소", "Zoom", "Zoomen", "Zoom",
  "Phóng to / thu nhỏ")
X(SC_OPACITY, "调透明度", "調整透明度", "Opacity", "不透明度", "불투명도", "Opacité", "Deckkraft", "Opacidad",
  "Chỉnh độ trong suốt")
X(SC_CLOSE, "关掉", "關閉", "Close", "閉じる", "닫기", "Fermer", "Schließen", "Cerrar",
  "Đóng ảnh ghim")
X(SC_TRANS_POPUP,
  "划词弹窗翻译", "劃詞彈窗翻譯", "Translate selection (popup)", "選択テキストをポップアップ翻訳", "선택 텍스트 빠른 번역", "Traduire la sélection (popup)", "Auswahl übersetzen (Popup)", "Traducir selección (popup)", "Dịch nhanh vùng chọn (Popup)")
X(SC_TRANS_WIN,
  "打开翻译窗口", "開啟翻譯視窗", "Open translator window", "翻訳ウィンドウを開く", "번역 창 열기", "Ouvrir la fenêtre de traduction", "Übersetzerfenster öffnen", "Abrir ventana del traductor", "Mở cửa sổ dịch")
X(SC_TRANS_DCTRL,
  "双击 Ctrl 快速翻译", "連按兩下 Ctrl 快速翻譯", "Double-tap Ctrl to translate", "Ctrl 2回押しで翻訳", "Ctrl 두 번 눌러 번역", "Double Ctrl pour traduire", "Doppel-Strg zum Übersetzen", "Doble Ctrl para traducir", "Nhấn đúp Ctrl để dịch nhanh")
X(SC_DICT,
  "打开离线词典", "開啟離線詞典", "Open offline dictionary", "オフライン辞書を開く", "오프라인 사전 열기", "Ouvrir le dictionnaire hors ligne", "Offline-Wörterbuch öffnen", "Abrir diccionario sin conexión", "Tra từ điển ngoại tuyến")
X(SC_GROW,
  "选大一点 / 小一点", "選大一點 / 小一點", "Bigger / smaller area", "範囲を広く / 狭く", "영역 넓게 / 좁게",
  "Zone plus grande / petite", "Bereich größer / kleiner", "Zona mayor / menor",
  "Mở rộng / thu hẹp vùng chọn")
X(SC_NUDGE, "挪一个像素", "移動一個像素", "Move by one pixel", "1 ピクセル移動", "1픽셀 이동",
  "Déplacer d'un pixel", "Um 1 Pixel verschieben", "Mover un píxel",
  "Dịch chuyển 1 điểm ảnh")
X(SC_NUDGE10, "挪十个像素", "移動十個像素", "Move by ten pixels", "10 ピクセル移動", "10픽셀 이동",
  "Déplacer de dix pixels", "Um 10 Pixel verschieben", "Mover diez píxeles",
  "Dịch chuyển 10 điểm ảnh")
X(SC_COLOR, "取颜色", "取色", "Pick a color", "色を取得", "색상 추출", "Prélever une couleur", "Farbe kopieren",
  "Copiar el color",
  "Lấy mã màu")
X(K_CLICK, "单击", "點一下", "Click", "クリック", "클릭", "Clic", "Klick", "Clic",
  "Nhấn chuột trái")
X(K_ENTER_DBL,
  "Enter 或 双击", "Enter 或 點兩下", "Enter or double-click", "Enter またはダブルクリック", "Enter 또는 더블클릭",
  "Enter ou double-clic", "Enter oder Doppelklick", "Enter o doble clic",
  "Enter hoặc nhấp đúp")
X(K_WHEEL, "滚轮", "滾輪", "Wheel", "ホイール", "휠", "Molette", "Mausrad", "Rueda",
  "Con lăn chuột")
X(K_CTRL_WHEEL, "Ctrl+滚轮", "Ctrl+滾輪", "Ctrl+Wheel", "Ctrl+ホイール", "Ctrl+휠", "Ctrl+Molette", "Ctrl+Mausrad",
  "Ctrl+Rueda",
  "Ctrl+Con lăn")
X(K_DBL_ESC,
  "双击 或 Esc", "點兩下 或 Esc", "Double-click or Esc", "ダブルクリックまたは Esc", "더블클릭 또는 Esc",
  "Double-clic ou Esc", "Doppelklick oder Esc", "Doble clic o Esc",
  "Nhấp đúp hoặc Esc")
X(K_WHEEL_CAP,
  "截图时滚轮", "截圖時滾輪", "Wheel while capturing", "キャプチャ中にホイール", "캡처 중 휠",
  "Molette pendant la capture", "Mausrad bei der Aufnahme", "Rueda al capturar",
  "Cuộn chuột khi chụp")
X(K_ARROWS, "方向键、W A S D", "方向鍵、W A S D", "Arrow keys, W A S D", "矢印キー、W A S D", "방향키, W A S D",
  "Flèches, W A S D", "Pfeiltasten, W A S D", "Flechas, W A S D",
  "Phím mũi tên, W A S D")
X(K_SHIFT_SAME, "同时按住 Shift", "同時按住 Shift", "The same with Shift", "Shift を押しながら", "Shift를 누른 채",
  "Les mêmes avec Shift", "Dieselben mit Shift", "Las mismas con Shift",
  "Giữ thêm phím Shift")
X(K_C_CAP,
  "截图时按 C", "截圖時按 C", "C while capturing", "キャプチャ中に C", "캡처 중 C", "C pendant la capture",
  "C bei der Aufnahme", "C al capturar",
  "Nhấn C khi chụp")
X(K_DOUBLE_CTRL,
  "连按两次 Ctrl", "連按兩次 Ctrl", "Double Ctrl", "Ctrl × 2", "Ctrl 두 번", "Ctrl × 2", "2× Strg", "Doble Ctrl", "Nhấn Ctrl 2 lần")
X(SC_UNSET, "（未设置）", "（未設定）", "(none)", "（未設定）", "(없음)", "(aucun)", "(nicht belegt)",
  "(sin asignar)",
  "(chưa đặt)")
/* the update page's status line */
X(U_CHECKING, "正在检查...", "正在檢查...", "Checking...", "確認中...", "확인 중...", "Recherche...",
  "Suche läuft...", "Buscando...",
  "Đang kiểm tra...")
X(U_CHECK_FAILED, "检查失败。", "檢查失敗。", "Check failed.", "確認に失敗しました。", "확인 실패.",
  "Échec de la recherche.", "Suche fehlgeschlagen.", "Error al buscar.",
  "Kiểm tra thất bại.")
X(U_NEWER,
  "有新版本：%s", "有新版本：%s", "New version: %s", "新バージョン：%s", "새 버전: %s",
  "Nouvelle version : %s", "Neue Version: %s", "Nueva versión: %s",
  "Có phiên bản mới: %s")
X(U_LATEST,
  "已是最新版本。", "已是最新版本。", "You're up to date.", "最新バージョンです。", "최신 버전입니다.",
  "Vous êtes à jour.", "Alles aktuell.", "Estás al día.",
  "Bạn đang dùng bản mới nhất.")
X(U_NONE,
  "还没有发布的版本。", "還沒有發布的版本。", "No release yet.", "まだリリースがありません。",
  "아직 공개된 버전이 없습니다.", "Aucune version publiée.", "Noch keine Version veröffentlicht.",
  "Aún no hay versiones.",
  "Chưa có bản phát hành nào.")
X(U_NET_FAILED,
  "检查失败，请检查网络。", "檢查失敗，請確認網路。", "Check failed. Is the network up?",
  "確認に失敗。接続を確認してください。", "확인 실패. 네트워크를 확인하세요.", "Échec. Vérifiez le réseau.",
  "Fehlgeschlagen. Netzwerk prüfen.", "Error. Revisa la conexión.",
  "Kiểm tra thất bại. Vui lòng kiểm tra mạng.")
X(U_CONFIRM,
  "更新时 sniplite 会重新启动，屏幕上的贴图会关掉。\n要继续吗？",
  "更新時 sniplite 會重新啟動，螢幕上的貼圖會關掉。\n要繼續嗎？",
  "Updating restarts sniplite and closes the pins on screen.\nContinue?",
  "更新すると sniplite が再起動し、画面上のピンは閉じられます。\n続けますか？",
  "업데이트하면 sniplite가 다시 시작되고 화면의 고정 이미지가 닫힙니다.\n계속할까요?",
  "La mise à jour relance sniplite et ferme les épingles à l'écran.\nContinuer ?",
  "Das Update startet sniplite neu und schließt die Pins auf dem Bildschirm.\nFortfahren?",
  "Al actualizar, sniplite se reinicia y se cierran las imágenes fijadas.\n¿Continuar?",
  "Cập nhật sẽ khởi động lại sniplite và đóng các ảnh đang ghim.\nBạn có muốn tiếp tục?")
X(U_DOWNLOADING, "正在下载...", "正在下載...", "Downloading...", "ダウンロード中...", "다운로드 중...",
  "Téléchargement...", "Download läuft...", "Descargando...",
  "Đang tải xuống...")
X(U_DOWNLOAD_PCT,
  "正在下载... %d%%", "正在下載... %d%%", "Downloading... %d%%", "ダウンロード中... %d%%", "다운로드 중... %d%%",
  "Téléchargement... %d%%", "Download läuft... %d%%", "Descargando... %d%%",
  "Đang tải xuống... %d%%")
X(U_DOWNLOAD_FAILED,
  "下载失败，请稍后再试。", "下載失敗，請稍後再試。", "Download failed. Try again later.",
  "ダウンロード失敗。後でお試しください。", "다운로드 실패. 나중에 다시 시도하세요.",
  "Échec. Réessayez plus tard.", "Fehlgeschlagen. Später erneut versuchen.", "Error. Inténtalo más tarde.",
  "Tải xuống thất bại. Vui lòng thử lại sau.")
X(U_INSTALLING, "正在安装...", "正在安裝...", "Installing...", "インストール中...", "설치 중...",
  "Installation...", "Installation läuft...", "Instalando...",
  "Đang cài đặt...")
X(U_INSTALL_FAILED,
  "安装失败。", "安裝失敗。", "Install failed.", "インストールに失敗しました。", "설치 실패.",
  "Échec de l'installation.", "Installation fehlgeschlagen.", "Error al instalar.",
  "Cài đặt thất bại.")
X(AUTOSTART_ADD_FAILED,
  "无法创建开机启动快捷方式。", "無法建立開機啟動捷徑。", "Cannot create the startup shortcut.",
  "スタートアップのショートカットを作成できません。", "시작 프로그램 바로 가기를 만들 수 없습니다.",
  "Impossible de créer le raccourci de démarrage.", "Die Autostart-Verknüpfung lässt sich nicht anlegen.",
  "No se puede crear el acceso directo de inicio.",
  "Không thể tạo lối tắt khởi động cùng Windows.")
X(AUTOSTART_DEL_FAILED,
  "无法删除开机启动快捷方式。", "無法刪除開機啟動捷徑。", "Cannot remove the startup shortcut.",
  "スタートアップのショートカットを削除できません。", "시작 프로그램 바로 가기를 삭제할 수 없습니다.",
  "Impossible de supprimer le raccourci de démarrage.", "Die Autostart-Verknüpfung lässt sich nicht löschen.",
  "No se puede quitar el acceso directo de inicio.",
  "Không thể xóa lối tắt khởi động cùng Windows.")

/* ---- uninstall (uninstall.c); the title is also the Start menu shortcut's name ---- */
X(UNINST_TITLE,
  "卸载 sniplite", "解除安裝 sniplite", "Uninstall sniplite", "sniplite のアンインストール", "sniplite 제거",
  "Désinstaller sniplite", "sniplite deinstallieren", "Desinstalar sniplite",
  "Gỡ cài đặt sniplite")
X(UNINST_CONFIRM,
  "要卸载 sniplite 吗？\n程序、设置和快捷方式都会删除。", "要解除安裝 sniplite 嗎？\n程式、設定和捷徑都會刪除。",
  "Uninstall sniplite?\nThe program, its settings and shortcuts will be removed.",
  "sniplite をアンインストールしますか？\nプログラム、設定、ショートカットが削除されます。",
  "sniplite를 제거할까요?\n프로그램, 설정, 바로 가기가 모두 삭제됩니다.",
  "Désinstaller sniplite ?\nLe programme, ses réglages et ses raccourcis seront supprimés.",
  "sniplite deinstallieren?\nProgramm, Einstellungen und Verknüpfungen werden entfernt.",
  "¿Desinstalar sniplite?\nSe eliminarán el programa, sus ajustes y sus accesos directos.",
  "Bạn có muốn gỡ cài đặt sniplite không?\nChương trình, cài đặt và các lối tắt sẽ bị xóa.")
X(UNINST_DONE,
  "sniplite 已卸载。", "sniplite 已解除安裝。", "sniplite was uninstalled.",
  "sniplite をアンインストールしました。", "sniplite가 제거되었습니다.", "sniplite a été désinstallé.",
  "sniplite wurde deinstalliert.", "sniplite se ha desinstalado.",
  "Đã gỡ cài đặt sniplite.")

/* ---- the comments at the top of sniplite.ini (config.c) ---- */
X(INI_1,
  "; sniplite 设置（删除本文件即恢复默认）\r\n", "; sniplite 設定（刪除本檔案即還原預設值）\r\n",
  "; sniplite settings (delete this file to reset them)\r\n",
  "; sniplite の設定（このファイルを削除すると既定に戻ります）\r\n",
  "; sniplite 설정 (이 파일을 지우면 기본값으로 돌아갑니다)\r\n",
  "; Réglages de sniplite (supprimez ce fichier pour les réinitialiser)\r\n",
  "; sniplite-Einstellungen (Datei löschen setzt sie zurück)\r\n",
  "; Ajustes de sniplite (borra este archivo para restablecerlos)\r\n",
  "; Cài đặt sniplite (xóa tệp này để khôi phục mặc định)\r\n")
X(INI_2,
  "; 热键写法：F1、Ctrl+Alt+A、Shift+PrtSc，none 表示不用\r\n",
  "; 快速鍵寫法：F1、Ctrl+Alt+A、Shift+PrtSc，none 表示不用\r\n",
  "; hotkeys: F1, Ctrl+Alt+A, Shift+PrtSc, or none\r\n",
  "; ホットキーの書き方：F1、Ctrl+Alt+A、Shift+PrtSc、使わないときは none\r\n",
  "; 단축키 형식: F1, Ctrl+Alt+A, Shift+PrtSc, 사용하지 않으면 none\r\n",
  "; raccourcis : F1, Ctrl+Alt+A, Shift+PrtSc, ou none\r\n",
  "; Tastenkürzel: F1, Ctrl+Alt+A, Shift+PrtSc oder none\r\n",
  "; atajos: F1, Ctrl+Alt+A, Shift+PrtSc, o none\r\n",
  "; Cách ghi phím tắt: F1, Ctrl+Alt+A, Shift+PrtSc, hoặc none để tắt\r\n")
X(INI_3,
  "; capture：dxgi 最快，gdi 最省内存\r\n", "; capture：dxgi 最快，gdi 最省記憶體\r\n",
  "; capture: dxgi is the fastest, gdi uses the least memory\r\n", "; capture：dxgi は最速、gdi は省メモリ\r\n",
  "; capture: dxgi가 가장 빠르고 gdi가 메모리를 가장 적게 씁니다\r\n",
  "; capture : dxgi est le plus rapide, gdi le plus économe en mémoire\r\n",
  "; capture: dxgi ist am schnellsten, gdi braucht am wenigsten Speicher\r\n",
  "; capture: dxgi es el más rápido, gdi el que menos memoria usa\r\n",
  "; capture: dxgi nhanh nhất, gdi tiết kiệm RAM nhất\r\n")

/* ---- the capture overlay (ov_*.S) ---- */
/* tool bar tooltips: the tools in the order of the buttons */
X(TIP_TOOL1, "矩形  Ctrl+1", "矩形  Ctrl+1", "Rectangle  Ctrl+1", "四角形  Ctrl+1", "사각형  Ctrl+1",
  "Rectangle  Ctrl+1", "Rechteck  Ctrl+1", "Rectángulo  Ctrl+1",
  "Hình chữ nhật  Ctrl+1")
X(TIP_TOOL2, "椭圆  Ctrl+2", "橢圓  Ctrl+2", "Ellipse  Ctrl+2", "楕円  Ctrl+2", "타원  Ctrl+2", "Ellipse  Ctrl+2",
  "Ellipse  Ctrl+2", "Elipse  Ctrl+2",
  "Hình elip  Ctrl+2")
X(TIP_TOOL3, "直线  Ctrl+3", "直線  Ctrl+3", "Line  Ctrl+3", "直線  Ctrl+3", "직선  Ctrl+3", "Ligne  Ctrl+3",
  "Linie  Ctrl+3", "Línea  Ctrl+3",
  "Đường thẳng  Ctrl+3")
X(TIP_TOOL4, "箭头  Ctrl+4", "箭頭  Ctrl+4", "Arrow  Ctrl+4", "矢印  Ctrl+4", "화살표  Ctrl+4", "Flèche  Ctrl+4",
  "Pfeil  Ctrl+4", "Flecha  Ctrl+4",
  "Mũi tên  Ctrl+4")
X(TIP_TOOL5, "画笔  Ctrl+5", "畫筆  Ctrl+5", "Pen  Ctrl+5", "ペン  Ctrl+5", "펜  Ctrl+5", "Crayon  Ctrl+5",
  "Stift  Ctrl+5", "Lápiz  Ctrl+5",
  "Bút vẽ  Ctrl+5")
X(TIP_TOOL6, "记号笔  Ctrl+6", "螢光筆  Ctrl+6", "Marker  Ctrl+6", "マーカー  Ctrl+6", "형광펜  Ctrl+6",
  "Surligneur  Ctrl+6", "Textmarker  Ctrl+6", "Resaltador  Ctrl+6",
  "Bút đánh dấu  Ctrl+6")
X(TIP_TOOL7, "马赛克  Ctrl+7", "馬賽克  Ctrl+7", "Mosaic  Ctrl+7", "モザイク  Ctrl+7", "모자이크  Ctrl+7",
  "Mosaïque  Ctrl+7", "Verpixeln  Ctrl+7", "Mosaico  Ctrl+7",
  "Làm mờ (Mosaic)  Ctrl+7")
X(TIP_TOOL8, "文字  Ctrl+8", "文字  Ctrl+8", "Text  Ctrl+8", "テキスト  Ctrl+8", "텍스트  Ctrl+8", "Texte  Ctrl+8",
  "Text  Ctrl+8", "Texto  Ctrl+8",
  "Chữ viết  Ctrl+8")
X(TIP_TOOL9, "序号  Ctrl+9", "序號  Ctrl+9", "Number  Ctrl+9", "番号  Ctrl+9", "번호  Ctrl+9", "Numéro  Ctrl+9",
  "Nummer  Ctrl+9", "Número  Ctrl+9",
  "Đánh số  Ctrl+9")
X(TIP_TOOL10, "聚光灯", "聚光燈", "Spotlight", "スポットライト", "스포트라이트", "Projecteur", "Spotlight", "Foco",
  "Làm nổi bật vùng")
X(TIP_TOOL11, "放大镜", "放大鏡", "Magnifier", "拡大鏡", "돋보기", "Loupe", "Lupe", "Lupa",
  "Kính lúp")
X(TIP_UNDO, "撤销  Ctrl+Z", "復原  Ctrl+Z", "Undo  Ctrl+Z", "元に戻す  Ctrl+Z", "실행 취소  Ctrl+Z",
  "Annuler  Ctrl+Z", "Rückgängig  Ctrl+Z", "Deshacer  Ctrl+Z",
  "Hoàn tác  Ctrl+Z")
X(TIP_REDO, "重做  Ctrl+Y", "重做  Ctrl+Y", "Redo  Ctrl+Y", "やり直し  Ctrl+Y", "다시 실행  Ctrl+Y",
  "Rétablir  Ctrl+Y", "Wiederholen  Ctrl+Y", "Rehacer  Ctrl+Y",
  "Làm lại  Ctrl+Y")
X(TIP_PIN,
  "贴到屏幕  Ctrl+T / F3", "貼到螢幕  Ctrl+T / F3", "Pin to the screen  Ctrl+T / F3", "画面にピン留め  Ctrl+T / F3",
  "화면에 고정  Ctrl+T / F3", "Épingler à l'écran  Ctrl+T / F3", "Anheften  Ctrl+T / F3",
  "Fijar en pantalla  Ctrl+T / F3",
  "Ghim lên màn hình  Ctrl+T / F3")
X(TIP_SAVE, "保存  Ctrl+S", "儲存  Ctrl+S", "Save  Ctrl+S", "保存  Ctrl+S", "저장  Ctrl+S", "Enregistrer  Ctrl+S",
  "Speichern  Ctrl+S", "Guardar  Ctrl+S",
  "Lưu ảnh  Ctrl+S")
X(TIP_QUIT, "退出  Esc", "取消  Esc", "Cancel  Esc", "キャンセル  Esc", "취소  Esc", "Quitter  Esc", "Abbrechen  Esc",
  "Cancelar  Esc",
  "Hủy bỏ  Esc")
X(TIP_COPY,
  "复制  Enter / Ctrl+C", "複製  Enter / Ctrl+C", "Copy  Enter / Ctrl+C", "コピー  Enter / Ctrl+C",
  "복사  Enter / Ctrl+C", "Copier  Enter / Ctrl+C", "Kopieren  Enter / Ctrl+C", "Copiar  Enter / Ctrl+C",
  "Sao chép  Enter / Ctrl+C")
X(TIP_OCR,
  "识别文字  Ctrl+O", "辨識文字  Ctrl+O", "Recognize text  Ctrl+O", "文字を読み取る  Ctrl+O", "텍스트 인식  Ctrl+O",
  "Reconnaître le texte  Ctrl+O", "Text erkennen  Ctrl+O", "Reconocer texto  Ctrl+O",
  "Nhận diện chữ  Ctrl+O")
X(TIP_OCRCOPY, "复制文字  Ctrl+Shift+C", "複製文字  Ctrl+Shift+C", "Copy text  Ctrl+Shift+C", "テキストをコピー  Ctrl+Shift+C",
  "텍스트 복사  Ctrl+Shift+C", "Copier le texte  Ctrl+Shift+C", "Text kopieren  Ctrl+Shift+C",
  "Copiar texto  Ctrl+Shift+C",
  "Sao chép chữ  Ctrl+Shift+C")
X(TIP_LONG, "长截图  Ctrl+L", "長截圖  Ctrl+L", "Scrolling capture  Ctrl+L", "スクロールキャプチャ  Ctrl+L", "스크롤 캡처  Ctrl+L",
  "Capture défilante  Ctrl+L", "Scrollaufnahme  Ctrl+L", "Captura con desplazamiento  Ctrl+L",
  "Chụp cuộn dài  Ctrl+L")
/* in the property bar, but two of the commands (B_FRONT and B_BACK follow B_LONG) */
X(TIP_FRONT, "置于顶层", "移到最上層", "Bring to front", "最前面へ移動", "맨 앞으로 가져오기", "Mettre au premier plan",
  "In den Vordergrund", "Traer al frente",
  "Đưa lên trên cùng")
X(TIP_BACK, "置于底层", "移到最下層", "Send to back", "最背面へ移動", "맨 뒤로 보내기", "Mettre à l'arrière-plan",
  "In den Hintergrund", "Enviar al fondo",
  "Đưa xuống dưới cùng")
X(TIP_COPYIMG,
  "复制图片  Ctrl+C", "複製圖片  Ctrl+C", "Copy image  Ctrl+C", "画像をコピー  Ctrl+C",
  "이미지 복사  Ctrl+C", "Copier l'image  Ctrl+C", "Bild kopieren  Ctrl+C", "Copiar imagen  Ctrl+C",
  "Sao chép ảnh  Ctrl+C")
X(TIP_RECORD,
  "录屏  Ctrl+R", "錄影  Ctrl+R", "Screen record  Ctrl+R", "画面録画  Ctrl+R",
  "화면 녹화  Ctrl+R", "Enregistrer  Ctrl+R", "Aufnehmen  Ctrl+R", "Grabar  Ctrl+R",
  "Quay màn hình  Ctrl+R")
/* the three sizes */
X(TIP_SIZE0, "细  (滚轮调节)", "細  (滾輪調整)", "Thin  (wheel to change)", "細い  (ホイールで調整)",
  "가늘게  (휠로 조절)", "Fin  (molette pour changer)", "Dünn  (Mausrad zum Ändern)", "Fino  (rueda para cambiar)",
  "Mảnh  (cuộn để chỉnh)")
X(TIP_SIZE1, "中  (滚轮调节)", "中  (滾輪調整)", "Medium  (wheel to change)", "普通  (ホイールで調整)",
  "보통  (휠로 조절)", "Moyen  (molette pour changer)", "Mittel  (Mausrad zum Ändern)",
  "Medio  (rueda para cambiar)",
  "Vừa  (cuộn để chỉnh)")
X(TIP_SIZE2, "粗  (滚轮调节)", "粗  (滾輪調整)", "Thick  (wheel to change)", "太い  (ホイールで調整)",
  "굵게  (휠로 조절)", "Épais  (molette pour changer)", "Dick  (Mausrad zum Ändern)",
  "Grueso  (rueda para cambiar)",
  "Dày  (cuộn để chỉnh)")
/* the magnifier's three sizes: its factors, the same in every language */
X(TIP_ZOOM2, "×2", "×2", "×2", "×2", "×2", "×2", "×2", "×2",
  "×2")
X(TIP_ZOOM3, "×3", "×3", "×3", "×3", "×3", "×3", "×3", "×3",
  "×3")
X(TIP_ZOOM4, "×4", "×4", "×4", "×4", "×4", "×4", "×4", "×4",
  "×4")
/* the eight colors in the order of the swatches */
X(COLOR_RED, "红色", "紅色", "Red", "赤", "빨강", "Rouge", "Rot", "Rojo",
  "Đỏ")
X(COLOR_ORANGE, "橙色", "橙色", "Orange", "オレンジ", "주황", "Orange", "Orange", "Naranja",
  "Cam")
X(COLOR_YELLOW, "黄色", "黃色", "Yellow", "黄", "노랑", "Jaune", "Gelb", "Amarillo",
  "Vàng")
X(COLOR_GREEN, "绿色", "綠色", "Green", "緑", "초록", "Vert", "Grün", "Verde",
  "Xanh lá")
X(COLOR_BLUE, "蓝色", "藍色", "Blue", "青", "파랑", "Bleu", "Blau", "Azul",
  "Xanh dương")
X(COLOR_PURPLE, "紫色", "紫色", "Purple", "紫", "보라", "Violet", "Violett", "Morado",
  "Tím")
X(COLOR_BLACK, "黑色", "黑色", "Black", "黒", "검정", "Noir", "Schwarz", "Negro",
  "Đen")
X(COLOR_WHITE, "白色", "白色", "White", "白", "흰색", "Blanc", "Weiß", "Blanco",
  "Trắng")
X(OV_SAVE_FAILED,
  "保存失败，请检查路径和权限。", "儲存失敗，請檢查路徑和權限。", "Save failed. Check the path and permissions.",
  "保存に失敗しました。パスと権限を確認してください。", "저장 실패. 경로와 권한을 확인하세요.",
  "Échec de l'enregistrement. Vérifiez le chemin et les droits.",
  "Speichern fehlgeschlagen. Pfad und Rechte prüfen.", "Error al guardar. Revisa la ruta y los permisos.",
  "Lưu thất bại. Vui lòng kiểm tra đường dẫn và quyền ghi.")

/* ---- pins (pin.c) ---- */
X(PIN_OPACITY, "不透明度 %d%%", "不透明度 %d%%", "Opacity %d%%", "不透明度 %d%%", "불투명도 %d%%", "Opacité %d%%",
  "Deckkraft %d%%", "Opacidad %d%%",
  "Độ mờ %d%%")
X(PIN_COPIED, "已复制", "已複製", "Copied", "コピーしました", "복사됨", "Copié", "Kopiert", "Copiado",
  "Đã sao chép")
X(PIN_SAVED, "已保存", "已儲存", "Saved", "保存しました", "저장됨", "Enregistré", "Gespeichert", "Guardado",
  "Đã lưu")
X(PIN_SAVE_FAILED, "保存失败", "儲存失敗", "Save failed", "保存できません", "저장 실패", "Échec", "Fehlgeschlagen",
  "Error al guardar",
  "Lưu thất bại")
X(PM_COPY, "复制\tCtrl+C", "複製\tCtrl+C", "Copy\tCtrl+C", "コピー\tCtrl+C", "복사\tCtrl+C", "Copier\tCtrl+C",
  "Kopieren\tCtrl+C", "Copiar\tCtrl+C",
  "Sao chép\tCtrl+C")
X(PM_SAVE,
  "另存为...\tCtrl+S", "另存新檔...\tCtrl+S", "Save as...\tCtrl+S", "名前を付けて保存...\tCtrl+S",
  "다른 이름으로 저장...\tCtrl+S", "Enregistrer sous...\tCtrl+S", "Speichern unter...\tCtrl+S",
  "Guardar como...\tCtrl+S",
  "Lưu thành...\tCtrl+S")
X(PM_RESET, "恢复原始大小", "原始大小", "Original size", "元のサイズに戻す", "원래 크기로", "Taille d'origine",
  "Originalgröße", "Tamaño original",
  "Kích thước gốc")
X(PM_CLOSE, "关闭\tEsc", "關閉\tEsc", "Close\tEsc", "閉じる\tEsc", "닫기\tEsc", "Fermer\tEsc", "Schließen\tEsc",
  "Cerrar\tEsc",
  "Đóng\tEsc")
X(PM_OCR, "复制文字", "複製文字", "Copy text", "テキストをコピー", "텍스트 복사", "Copier le texte", "Text kopieren",
  "Copiar texto",
  "Sao chép chữ (OCR)")
X(PM_TRANSLATE,
  "翻译文字", "翻譯文字", "Translate text", "テキストを翻訳", "텍스트 번역", "Traduire le texte", "Text übersetzen", "Traducir texto", "Dịch văn bản (OCR)")
X(PM_TOP_ALL, "置顶所有贴图", "置頂所有貼圖", "All pins on top", "すべてのピンを手前に表示", "모든 고정 이미지를 위에",
  "Toutes les épingles au premier plan", "Alle Pins im Vordergrund", "Todas las imágenes siempre visibles",
  "Luôn nổi tất cả ảnh ghim")
X(PM_TOP, "置顶这个贴图", "置頂這張貼圖", "This pin on top", "このピンを手前に表示", "이 고정 이미지를 위에",
  "Cette épingle au premier plan", "Diesen Pin im Vordergrund", "Esta imagen siempre visible",
  "Luôn nổi ảnh ghim này")

/* ---- text recognition (ocr.c) ---- */
X(OCR_WORKING, "正在识别...", "正在辨識...", "Reading the text...", "読み取り中...", "인식 중...",
  "Lecture du texte...", "Text wird erkannt...", "Leyendo el texto...",
  "Đang nhận diện chữ...")
X(OCR_COPIED, "文字已复制", "文字已複製", "Text copied", "テキストをコピーしました", "텍스트 복사됨", "Texte copié",
  "Text kopiert", "Texto copiado",
  "Đã sao chép chữ")
X(QUICK_SAVED, "截图已保存", "截圖已儲存", "Screenshot saved", "スクリーンショットを保存しました", "스크린샷 저장됨",
  "Capture enregistrée", "Screenshot gespeichert", "Captura guardada",
  "Đã lưu ảnh chụp")
X(OCR_NONE, "没有识别到文字", "沒有辨識到文字", "No text found", "文字が見つかりません", "텍스트를 찾지 못했습니다",
  "Aucun texte trouvé", "Kein Text gefunden", "No se encontró texto",
  "Không tìm thấy chữ")
X(OCR_MISSING,
  "还没有安装文字识别模块", "尚未安裝文字辨識模組", "The text recognition module is not installed",
  "文字認識モジュールがインストールされていません", "텍스트 인식 모듈이 설치되지 않았습니다",
  "Le module de reconnaissance de texte n'est pas installé", "Das Texterkennungsmodul ist nicht installiert",
  "El módulo de reconocimiento de texto no está instalado",
  "Chưa cài đặt mô-đun nhận diện chữ OCR")
X(OCR_FAILED, "识别失败", "辨識失敗", "Text recognition failed", "文字認識に失敗しました", "텍스트 인식 실패",
  "Échec de la reconnaissance", "Texterkennung fehlgeschlagen", "Error al reconocer el texto",
  "Nhận diện chữ thất bại")
X(OCR_COPY, "复制", "複製", "Copy", "コピー", "복사", "Copier", "Kopieren", "Copiar",
  "Sao chép")
X(OCR_TABLE, "表格", "表格", "Table", "表", "표", "Tableau", "Tabelle", "Tabla",
  "Bảng")
X(OCR_TRANSLATE,
  "翻译", "翻譯", "Translate", "翻訳", "번역", "Traduire", "Übersetzen", "Traducir", "Dịch")

/* ---- the long screenshot (scroll.c) ---- */
X(LONG_HINT, "滚动页面，自动拼接", "捲動頁面，自動拼接", "Scroll the page: it is stitched as you go", "ページをスクロールすると自動でつなぎます",
  "페이지를 스크롤하면 자동으로 이어 붙입니다", "Faites défiler la page : elle est assemblée au fur et à mesure",
  "Seite scrollen: sie wird laufend zusammengesetzt", "Desplaza la página: se va uniendo sola",
  "Cuộn trang, ảnh sẽ tự động ghép nối")
X(LONG_LOST, "滚得太快了，往回滚一点", "捲得太快了，往回捲一點", "Too fast: scroll back a little", "速すぎます。少し戻してください", "너무 빠릅니다. 조금 되돌려 주세요",
  "Trop vite : revenez un peu en arrière", "Zu schnell: ein Stück zurückscrollen",
  "Demasiado rápido: vuelve un poco atrás",
  "Cuộn quá nhanh, hãy cuộn ngược lại một chút")
X(LONG_FULL, "已经到最大长度", "已達最大長度", "As long as it can get", "これ以上は長くできません", "최대 길이에 도달했습니다",
  "Longueur maximale atteinte", "Maximale Länge erreicht", "Longitud máxima alcanzada",
  "Đã đạt độ dài tối đa")

/* ---- preferences: the text recognition page (settings.c, ocr_get.c) ---- */
X(O_STATE_NONE, "文字识别模块：未安装", "文字辨識模組：未安裝", "Text recognition module: not installed", "文字認識モジュール: 未インストール",
  "텍스트 인식 모듈: 설치되지 않음", "Module de reconnaissance de texte : non installé", "Texterkennungsmodul: nicht installiert",
  "Módulo de reconocimiento de texto: no instalado",
  "Mô-đun nhận diện chữ: chưa cài đặt")
X(O_STATE_OK, "文字识别模块：已安装（%d MB）", "文字辨識模組：已安裝（%d MB）", "Text recognition module: installed (%d MB)",
  "文字認識モジュール: インストール済み (%d MB)", "텍스트 인식 모듈: 설치됨 (%d MB)", "Module de reconnaissance de texte : installé (%d Mo)",
  "Texterkennungsmodul: installiert (%d MB)", "Módulo de reconocimiento de texto: instalado (%d MB)",
  "Mô-đun nhận diện chữ: đã cài đặt (%d MB)")
X(O_INSTALL_BTN, "下载并安装", "下載並安裝", "Download and install", "ダウンロードして導入", "다운로드 및 설치", "Télécharger et installer",
  "Laden und installieren", "Descargar e instalar",
  "Tải xuống và cài đặt")
X(O_CANCEL_BTN, "取消", "取消", "Cancel", "キャンセル", "취소", "Annuler", "Abbrechen", "Cancelar",
  "Hủy")
X(O_REMOVE_BTN, "删除模块", "移除模組", "Remove", "削除", "제거", "Supprimer", "Entfernen", "Quitar",
  "Gỡ mô-đun")
X(O_CHECK_FAILED, "下载的文件校验没有通过，请再试一次。", "下載的檔案驗證失敗，請再試一次。", "The download did not pass verification. Try again.",
  "ダウンロードしたファイルを検証できませんでした。もう一度お試しください。", "다운로드한 파일을 확인하지 못했습니다. 다시 시도하세요.",
  "Le fichier téléchargé n'a pas pu être vérifié. Réessayez.",
  "Der Download hat die Prüfung nicht bestanden. Bitte erneut versuchen.",
  "La descarga no superó la verificación. Inténtalo de nuevo.",
  "Tệp tải về không khớp mã kiểm tra. Vui lòng thử lại.")
X(O_WRITE_FAILED, "无法写入程序所在的文件夹。", "無法寫入程式所在的資料夾。", "Cannot write to the program's folder.", "プログラムのフォルダーに書き込めません。",
  "프로그램 폴더에 쓸 수 없습니다.", "Impossible d'écrire dans le dossier du programme.",
  "In den Programmordner kann nicht geschrieben werden.", "No se puede escribir en la carpeta del programa.",
  "Không thể ghi vào thư mục chương trình.")
X(O_HINT,
  "可选模块，下载约 12 MB，装好后占 23 MB。用来识别截图里的文字和表格，全部在本机完成，不联网。\n模型是 PaddleOCR PP-OCRv6，运行库是 ONNX Runtime，从 sniplite 的 GitHub 发布页下载，附带它们的许可证。",
  "選用模組，下載約 12 MB，安裝後佔 23 MB。用來辨識截圖裡的文字和表格，全部在本機完成，不連網。\n模型是 PaddleOCR PP-OCRv6，執行庫是 ONNX Runtime，從 sniplite 的 GitHub 發布頁下載，附帶它們的授權條款。",
  "Optional: a 12 MB download, 23 MB installed. It reads the text and tables in a capture, entirely on this computer.\nModels: PaddleOCR PP-OCRv6. Runtime: ONNX Runtime. Downloaded from sniplite's releases on GitHub, with their licenses.",
  "オプション: ダウンロード約 12 MB、導入後 23 MB。キャプチャ内の文字と表を、このパソコンだけで読み取ります。\nモデルは PaddleOCR PP-OCRv6、ランタイムは ONNX Runtime。sniplite の GitHub リリースから、ライセンスとともに取得します。",
  "선택 모듈: 다운로드 약 12 MB, 설치 후 23 MB. 캡처의 글자와 표를 이 컴퓨터에서만 읽습니다.\n모델은 PaddleOCR PP-OCRv6, 런타임은 ONNX Runtime이며 sniplite의 GitHub 릴리스에서 라이선스와 함께 받습니다.",
  "Facultatif : 12 Mo à télécharger, 23 Mo installés. Lit le texte et les tableaux d'une capture, entièrement sur cet ordinateur.\nModèles : PaddleOCR PP-OCRv6. Moteur : ONNX Runtime. Source : la page GitHub de sniplite, avec leurs licences.",
  "Optional: 12 MB Download, 23 MB installiert. Liest Text und Tabellen einer Aufnahme, vollständig auf diesem Computer.\nModelle: PaddleOCR PP-OCRv6. Laufzeit: ONNX Runtime. Geladen von der GitHub-Seite von sniplite, samt Lizenzen.",
  "Opcional: 12 MB de descarga, 23 MB instalado. Lee el texto y las tablas de una captura, todo en este equipo.\nModelos: PaddleOCR PP-OCRv6. Motor: ONNX Runtime. Se descargan de la página de sniplite en GitHub, con sus licencias.",
  "Mô-đun tùy chọn: tải khoảng 12 MB, chiếm 23 MB sau khi cài. Nhận diện chữ và bảng trong ảnh chụp hoàn toàn ngoại tuyến trên máy.\nMô hình: PaddleOCR PP-OCRv6. Nền tảng: ONNX Runtime. Tải từ trang phát hành GitHub của sniplite kèm giấy phép.")

/* ---- the save dialog (image.S); | stands for the separator between filter parts ---- */
X(SAVE_FILTER,
  "PNG 图片 (*.png)|*.png|JPEG 图片 (*.jpg)|*.jpg;*.jpeg|BMP 图片 (*.bmp)|*.bmp|",
  "PNG 圖片 (*.png)|*.png|JPEG 圖片 (*.jpg)|*.jpg;*.jpeg|BMP 圖片 (*.bmp)|*.bmp|",
  "PNG image (*.png)|*.png|JPEG image (*.jpg)|*.jpg;*.jpeg|BMP image (*.bmp)|*.bmp|",
  "PNG 画像 (*.png)|*.png|JPEG 画像 (*.jpg)|*.jpg;*.jpeg|BMP 画像 (*.bmp)|*.bmp|",
  "PNG 이미지 (*.png)|*.png|JPEG 이미지 (*.jpg)|*.jpg;*.jpeg|BMP 이미지 (*.bmp)|*.bmp|",
  "Image PNG (*.png)|*.png|Image JPEG (*.jpg)|*.jpg;*.jpeg|Image BMP (*.bmp)|*.bmp|",
  "PNG-Bild (*.png)|*.png|JPEG-Bild (*.jpg)|*.jpg;*.jpeg|BMP-Bild (*.bmp)|*.bmp|",
  "Imagen PNG (*.png)|*.png|Imagen JPEG (*.jpg)|*.jpg;*.jpeg|Imagen BMP (*.bmp)|*.bmp|",
  "Ảnh PNG (*.png)|*.png|Ảnh JPEG (*.jpg)|*.jpg;*.jpeg|Ảnh BMP (*.bmp)|*.bmp|")
X(SAVE_TITLE, "保存截图", "儲存截圖", "Save the capture", "キャプチャを保存", "캡처 저장",
  "Enregistrer la capture", "Aufnahme speichern", "Guardar captura",
  "Lưu ảnh chụp")
X(TR_SVC_LABEL,
  "翻译服务:", "翻譯服務:", "Service:", "翻訳サービス:", "번역 서비스:", "Service :", "Dienst:", "Servicio:", "Dịch vụ dịch:")
X(TR_SVC_GOOGLE,
  "Google 翻译", "Google 翻譯", "Google Translate", "Google 翻訳", "Google 번역", "Google Traduction", "Google Übersetzer", "Google Traductor", "Google Dịch")
X(TR_SVC_MYMEMORY,
  "MyMemory", "MyMemory", "MyMemory", "MyMemory", "MyMemory", "MyMemory", "MyMemory", "MyMemory", "MyMemory")
X(TR_SVC_DICT,
  "离线词典", "離線詞典", "Offline Dictionary", "オフライン辞書", "오프라인 사전", "Dictionnaire hors ligne", "Offline-Wörterbuch", "Diccionario local", "Từ điển ngoại tuyến")
X(TR_SRC_LABEL,
  "源语言:", "來源語言:", "From:", "翻訳元:", "원본 언어:", "Source :", "Ausgangssprache:", "Origen:", "Ngôn ngữ nguồn:")
X(TR_DST_LABEL,
  "目标语言:", "目標語言:", "To:", "翻訳先:", "대상 언어:", "Cible :", "Zielsprache:", "Destino:", "Ngôn ngữ đích:")
X(TR_ALT_LABEL,
  "第二目标语言:", "第二目標語言:", "Secondary target:", "第2翻訳先:", "보조 대상 언어:", "Cible secondaire :", "Zweitsprache:", "Destino altern.:", "Đích phụ (tự đảo):")
X(TR_DOUBLE_CTRL,
  "连按两次 Ctrl 快速翻译选中文本（类似 QTranslate）", "連按兩次 Ctrl 快速翻譯選取文字（類似 QTranslate）", "Double-tap Ctrl to translate selected text (QTranslate style)", "Ctrl を2回押して選択テキストを翻訳（QTranslate 風）", "Ctrl 키를 두 번 눌러 선택 텍스트 번역 (QTranslate 방식)", "Double Ctrl pour traduire la sélection (style QTranslate)", "Doppel-Strg übersetzt markierten Text (wie QTranslate)", "Doble Ctrl para traducir texto seleccionado (estilo QTranslate)", "Nhấn phím Ctrl hai lần để dịch vùng chọn (giống QTranslate)")
X(TR_MOUSE_MODE,
  "鼠标划词后显示悬浮翻译图标", "滑鼠選字後顯示懸浮翻譯圖示", "Show floating translate icon after selecting text with mouse", "マウスで選択すると翻訳アイコンを表示", "마우스로 텍스트 선택 시 번역 아이콘 표시", "Afficher une icône flottante après sélection à la souris", "Übersetzungssymbol bei Textauswahl mit der Maus anzeigen", "Mostrar icono flotante al seleccionar texto con el ratón", "Hiện biểu tượng dịch nổi khi bôi đen văn bản bằng chuột")
X(TR_INSTANT,
  "在翻译窗口中输入时自动翻译", "在翻譯視窗中輸入時自動翻譯", "Translate automatically while typing in the translator window", "翻訳ウィンドウで入力中に自動翻訳する", "번역 창에서 입력 시 자동 번역", "Traduire automatiquement lors de la saisie", "Im Übersetzerfenster beim Tippen automatisch übersetzen", "Traducir automáticamente al escribir en el traductor", "Tự động dịch khi ngừng gõ trong cửa sổ dịch")
X(TR_POPUP_PIN,
  "保持翻译弹窗显示，直到按 Esc 或关闭", "保持翻譯彈窗顯示，直到按 Esc 或關閉", "Keep translation popup open until Esc or closed", "Esc または閉じるまでポップアップを表示したままにする", "Esc 또는 닫기 전까지 번역 팝업 유지", "Garder la fenêtre popup ouverte jusqu'à Échap ou fermeture", "Übersetzungs-Popup bis Esc oder Schließen geöffnet lassen", "Mantener la ventana emergente abierta hasta pulsar Esc", "Giữ hộp dịch nổi mở cho đến khi bấm Esc hoặc đóng")
X(TR_HINT,
  "在任意程序中选中文字后按快捷键或连按两次 Ctrl 即可弹窗翻译。若源文字已是目标语言，将自动译为第二目标语言。", "在任意程式中選取文字後按快速鍵或連按兩次 Ctrl 即可彈窗翻譯。若來源文字已是目標語言，將自動譯為第二目標語言。", "Select text in any app and press the hotkey or double-tap Ctrl for an instant popup. Text already in the target language automatically translates to the secondary target.", "任意のアプリで文字を選び、ホットキーまたは Ctrl 2回押しで即座に翻訳します。翻訳先と同じ言語の場合は第2翻訳先へ自動切替します。", "어느 앱에서든 텍스트를 선택한 뒤 단축키나 Ctrl 두 번 누르기로 바로 번역합니다. 이미 대상 언어인 경우 보조 언어로 자동 전환됩니다.", "Sélectionnez du texte puis utilisez le raccourci ou double Ctrl. Un texte déjà dans la langue cible est traduit vers la langue secondaire.", "Text markieren und Tastenkürzel oder Doppel-Strg drücken. Text in der Zielsprache wird automatisch in die Zweitsprache übersetzt.", "Selecciona texto y pulsa el atajo o doble Ctrl. Si el texto ya está en el idioma destino, se traduce al idioma alternativo.", "Bôi đen chữ ở bất kỳ ứng dụng nào rồi nhấn phím tắt hoặc Ctrl 2 lần để dịch ngay. Nếu văn bản đã là ngôn ngữ đích, hệ thống tự động dịch sang ngôn ngữ đích phụ.")
X(TR_TITLE,
  "sniplite — 翻译", "sniplite — 翻譯", "sniplite — Translate", "sniplite — 翻訳", "sniplite — 번역", "sniplite — Traduction", "sniplite — Übersetzer", "sniplite — Traductor", "sniplite — Dịch thuật")
X(TR_BTN_TRANSLATE,
  "翻译", "翻譯", "Translate", "翻訳", "번역", "Traduire", "Übersetzen", "Traducir", "Dịch")
X(TR_BTN_COPY,
  "复制", "複製", "Copy", "コピー", "복사", "Copier", "Kopieren", "Copiar", "Sao chép")
X(TR_BTN_REPLACE,
  "替换", "取代", "Replace", "置換", "바꾸기", "Remplacer", "Ersetzen", "Reemplazar", "Thay thế")
X(TR_BTN_PIN,
  "贴图", "貼圖", "Pin", "ピン留め", "고정", "Épingler", "Anheften", "Fijar", "Ghim")
X(TR_BTN_LISTEN,
  "朗读", "朗讀", "Listen", "読み上げ", "듣기", "Écouter", "Vorlesen", "Escuchar", "Nghe")
X(TR_BTN_LISTEN_SRC,
  "读原文", "讀原文", "Listen src", "原文を聞く", "원문 듣기", "Source", "Original", "Origen", "Nghe gốc")
X(TR_BTN_LISTEN_DST,
  "读译文", "讀譯文", "Listen dst", "訳文を聞く", "번역 듣기", "Traduction", "Ziel", "Destino", "Nghe dịch")
X(TR_BTN_CLEAR,
  "清空", "清除", "Clear", "クリア", "지우기", "Effacer", "Leeren", "Limpiar", "Xóa")
X(TR_BTN_EXPAND,
  "窗口", "視窗", "Window", "ウィンドウ", "창 열기", "Fenêtre", "Fenster", "Ventana", "Cửa sổ")
X(TR_BTN_TOP,
  "置顶", "置頂", "Top", "最前面", "항상 위", "Dessus", "Oben", "Fijar", "Ghim hộp")
X(TR_WORKING,
  "正在翻译...", "正在翻譯...", "Translating...", "翻訳中...", "번역 중...", "Traduction...", "Übersetze...", "Traduciendo...", "Đang dịch...")
X(TR_FAILED,
  "翻译失败，请检查网络连接。", "翻譯失敗，請檢查網路連線。", "Translation failed. Check your network connection.", "翻訳に失敗しました。ネットワーク接続を確認してください。", "번역 실패. 네트워크 연결을 확인하세요.", "Échec de la traduction. Vérifiez votre connexion.", "Übersetzung fehlgeschlagen. Netzwerk prüfen.", "Error al traducir. Revisa tu conexión.", "Không thể dịch. Vui lòng kiểm tra kết nối mạng.")
X(TR_COPIED,
  "译文已复制", "譯文已複製", "Translation copied", "翻訳をコピーしました", "번역 복사됨", "Traduction copiée", "Übersetzung kopiert", "Traducción copiada", "Đã sao chép bản dịch")
X(TR_NO_TEXT,
  "没有可翻译的文本", "沒有可翻譯的文字", "No text to translate", "翻訳するテキストがありません", "번역할 텍스트가 없습니다", "Aucun texte à traduire", "Kein Text zum Übersetzen", "No hay texto para traducir", "Không có văn bản để dịch")
X(TR_AUTO,
  "自动检测", "自動偵測", "Auto detect", "自動検出", "자동 감지", "Détection auto", "Automatisch", "Detectar idioma", "Tự phát hiện")
X(TR_DICT_TITLE,
  "词典", "詞典", "Dictionary", "辞書", "사전", "Dictionnaire", "Wörterbuch", "Diccionario", "Từ điển")
X(TR_TTS_FAILED,
  "无法播放语音", "無法播放語音", "Speech playback failed", "音声を再生できません", "음성 재생 실패", "Lecture vocale impossible", "Sprachausgabe fehlgeschlagen", "Error al reproducir voz", "Không thể phát âm")
X(TR_LANG_VI,
  "越南语", "越南語", "Vietnamese", "ベトナム語", "베트남어", "Vietnamien", "Vietnamesisch", "Vietnamita", "Tiếng Việt")
X(TR_LANG_EN,
  "英语", "英語", "English", "英語", "영어", "Anglais", "Englisch", "Inglés", "Tiếng Anh")
X(TR_LANG_ZH_CN,
  "简体中文", "簡體中文", "Chinese (Simplified)", "中国語 (簡体)", "중국어 (간체)", "Chinois (simpl.)", "Chinesisch (vereinf.)", "Chino (simpl.)", "Tiếng Trung (Giản thể)")
X(TR_LANG_ZH_TW,
  "繁体中文", "繁體中文", "Chinese (Traditional)", "中国語 (繁体)", "중국어 (번체)", "Chinois (trad.)", "Chinesisch (trad.)", "Chino (trad.)", "Tiếng Trung (Phồn thể)")
X(TR_LANG_JA,
  "日语", "日語", "Japanese", "日本語", "일본어", "Japonais", "Japanisch", "Japonés", "Tiếng Nhật")
X(TR_LANG_KO,
  "韩语", "韓語", "Korean", "韓国語", "한국어", "Coréen", "Koreanisch", "Coreano", "Tiếng Hàn")
X(TR_LANG_FR,
  "法语", "法語", "French", "フランス語", "프랑스어", "Français", "Französisch", "Francés", "Tiếng Pháp")
X(TR_LANG_DE,
  "德语", "德語", "German", "ドイツ語", "독일어", "Allemand", "Deutsch", "Alemán", "Tiếng Đức")
X(TR_LANG_ES,
  "西班牙语", "西班牙語", "Spanish", "スペイン語", "스페인어", "Espagnol", "Spanisch", "Español", "Tiếng Tây Ban Nha")
X(TR_LANG_RU,
  "俄语", "俄語", "Russian", "ロシア語", "러시아어", "Russe", "Russisch", "Ruso", "Tiếng Nga")
X(TR_LANG_TH,
  "泰语", "泰語", "Thai", "タイ語", "태국어", "Thaï", "Thailändisch", "Tailandés", "Tiếng Thái")
X(TR_LANG_ID,
  "印尼语", "印尼語", "Indonesian", "インドネシア語", "인도네시아어", "Indonésien", "Indonesisch", "Indonesio", "Tiếng Indonesia")
X(TR_LANG_PT,
  "葡萄牙语", "葡萄牙語", "Portuguese", "ポルトガル語", "포르투갈어", "Portugais", "Portugiesisch", "Portugués", "Tiếng Bồ Đào Nha")
X(TR_LANG_IT,
  "意大利语", "義大利語", "Italian", "イタリア語", "이탈리아어", "Italien", "Italienisch", "Italiano", "Tiếng Ý")
X(TR_POS_NOUN,
  "名词", "名詞", "noun", "名詞", "명사", "nom", "Substantiv", "sustantivo", "Danh từ")
X(TR_POS_VERB,
  "动词", "動詞", "verb", "動詞", "동사", "verbe", "Verb", "verbo", "Động từ")
X(TR_POS_ADJ,
  "形容词", "形容詞", "adjective", "形容詞", "형용사", "adjectif", "Adjektiv", "adjetivo", "Tính từ")
X(TR_POS_ADV,
  "副词", "副詞", "adverb", "副詞", "부사", "adverbe", "Adverb", "adverbio", "Trạng từ")
X(TR_POS_PREP,
  "介词", "介詞", "preposition", "前置詞", "전치사", "préposition", "Präposition", "preposición", "Giới từ")
X(TR_POS_CONJ,
  "连词", "連詞", "conjunction", "接続詞", "접속사", "conjonction", "Konjunktion", "conjunción", "Liên từ")
X(TR_POS_PRON,
  "代词", "代詞", "pronoun", "代名詞", "대명사", "pronom", "Pronomen", "pronombre", "Đại từ")
X(TR_POS_INTERJ,
  "感叹词", "感嘆詞", "interjection", "間投詞", "감탄사", "interjection", "Interjektion", "interjección", "Thán từ")

/* ---- Offline Dictionary & Plugin Store (dict.c, translate.c, settings.c) ---- */
X(D_TITLE,
  "sniplite — 离线词典", "sniplite — 離線詞典", "sniplite — Dictionary", "sniplite — 辞書", "sniplite — 사전",
  "sniplite — Dictionnaire", "sniplite — Wörterbuch", "sniplite — Diccionario", "sniplite — Từ điển")
X(D_ALL_PACKS,
  "所有已启用词典", "所有已啟用詞典", "All enabled dictionaries", "すべての有効な辞書", "활성화된 모든 사전",
  "Tous les dictionnaires", "Alle aktiven Wörterbücher", "Todos los diccionarios", "Tất cả từ điển đang bật")
X(D_STORE_BTN,
  "词典商店…", "詞典商店…", "Plugins…", "辞書追加…", "사전 저장소…",
  "Plugins…", "Plugins…", "Plugins…", "Kho từ điển…")
X(D_BTN_DICT,
  "词典", "詞典", "Dict", "辞書", "사전", "Dico", "Lexikon", "Dicc.", "Từ điển")
X(D_SEARCH_HINT,
  "输入英文、中文或韩文单词…", "輸入英文、中文或韓文單字…", "Type an English, Chinese, or Korean word…",
  "英・中・韓の単語を入力…", "영어, 중국어 또는 한국어 단어 입력…", "Saisissez un mot (EN, ZH, KO)…",
  "Wort eingeben (EN, ZH, KO)…", "Escribe una palabra (EN, ZH, KO)…", "Nhập từ tiếng Anh, Trung hoặc Hàn cần tra…")
X(D_NO_PACKS,
  "尚未安装离线词典插件。\r\n\r\n请点击上方「词典商店…」下载英越、中越、韩越词典，或导入本地 .sldict / .tsv 词典文件。",
  "尚未安裝離線詞典外掛。\r\n\r\n請點擊上方「詞典商店…」下載英越、中越、韓越詞典，或匯入本機 .sldict / .tsv 詞典檔。",
  "No offline dictionary plugins installed yet.\r\n\r\nClick 'Plugins…' above to download English–Vietnamese, Chinese–Vietnamese, or Korean–Vietnamese dictionaries, or import a local .sldict / .tsv file.",
  "オフライン辞書プラグインがまだインストールされていません。\r\n\r\n上の「辞書追加…」からダウンロードするか、ローカルの .sldict / .tsv をインポートしてください。",
  "설치된 오프라인 사전 플러그인이 없습니다.\r\n\r\n위의 '사전 저장소…'를 클릭하여 사전을 다운로드하거나 로컬 .sldict / .tsv 파일을 가져오세요.",
  "Aucun dictionnaire hors ligne installé.\r\n\r\nCliquez sur « Plugins… » pour télécharger ou importer un fichier .sldict / .tsv.",
  "Noch keine Offline-Wörterbücher installiert.\r\n\r\nKlicken Sie auf „Plugins…“, um Pakete herunterzuladen oder .sldict / .tsv zu importieren.",
  "No hay diccionarios sin conexión instalados.\r\n\r\nHaz clic en 'Plugins…' para descargar o importar archivos .sldict / .tsv.",
  "Chưa có gói từ điển ngoại tuyến nào được cài đặt.\r\n\r\nHãy nhấn nút \"Kho từ điển…\" phía trên để tải gói từ điển Anh - Việt, Trung - Việt, Hàn - Việt hoặc nhập tệp .sldict / .tsv từ máy.")
X(D_NOT_FOUND,
  "未在已启用的词典中找到该词条。", "未在已啟用的詞典中找到該詞條。", "No entry found in enabled dictionaries.",
  "有効な辞書に一致する項目が見つかりません。", "활성화된 사전에서 항목을 찾을 수 없습니다.",
  "Aucune entrée trouvée dans les dictionnaires actifs.", "Kein Eintrag in den aktiven Wörterbüchern gefunden.",
  "No se encontró ninguna entrada en los diccionarios activos.", "Không tìm thấy mục từ này trong các gói từ điển đang bật.")
X(D_PACKS_LOADED,
  "已加载 %d 个词典插件", "已載入 %d 個詞典外掛", "%d dictionary plugin(s) loaded",
  "%d 個の辞書プラグインを読み込み済み", "%d개 사전 플러그인 로드됨",
  "%d plugin(s) de dictionnaire chargé(s)", "%d Wörterbuch-Plugin(s) geladen",
  "%d plugin(s) de diccionario cargado(s)", "Đã nạp %d gói từ điển")
X(D_COL_NAME,
  "词典名称", "詞典名稱", "Dictionary", "辞書名", "사전 이름", "Dictionnaire", "Wörterbuch", "Diccionario", "Tên gói từ điển")
X(D_COL_LANG,
  "语言", "語言", "Lang", "言語", "언어", "Langue", "Sprache", "Idioma", "Cặp")
X(D_COL_ENTRIES,
  "词条", "詞條", "Entries", "語数", "표제어", "Entrées", "Einträge", "Entradas", "Số từ")
X(D_COL_SIZE,
  "大小", "大小", "Size", "容量", "크기", "Taille", "Größe", "Tamaño", "Dung lượng")
X(D_COL_STATE,
  "状态", "狀態", "Status", "状態", "상태", "État", "Status", "Estado", "Trạng thái")
X(D_ST_INSTALLED,
  "已安装", "已安裝", "Installed", "導入済", "설치됨", "Installé", "Installiert", "Instalado", "Đã cài")
X(D_ST_AVAILABLE,
  "可下载", "可下載", "Available", "利用可", "다운로드 가능", "Disponible", "Verfügbar", "Disponible", "Có sẵn")
X(D_ST_UPDATE,
  "有更新", "有更新", "Update", "更新あり", "업데이트", "Màj", "Update", "Actualizar", "Có bản mới")
X(D_ST_LOCAL,
  "本地", "本機", "Local", "ローカル", "로컬", "Local", "Lokal", "Local", "Cục bộ")
X(D_BTN_INSTALL,
  "下载安装", "下載安裝", "Install", "導入", "설치", "Installer", "Installieren", "Instalar", "Tải / Cài đặt")
X(D_BTN_UPDATE,
  "更新", "更新", "Update", "更新", "업데이트", "Mettre à jour", "Aktualisieren", "Actualizar", "Cập nhật")
X(D_BTN_REMOVE,
  "卸载", "移除", "Remove", "削除", "제거", "Supprimer", "Entfernen", "Quitar", "Gỡ bỏ")
X(D_BTN_REFRESH,
  "刷新列表", "重新整理", "Refresh", "更新", "새로고침", "Actualiser", "Aktualisieren", "Actualizar", "Làm mới")
X(D_BTN_IMPORT,
  "导入文件…", "匯入檔案…", "Import…", "インポート…", "가져오기…", "Importer…", "Importieren…", "Importar…", "Nhập file…")
X(D_BTN_FOLDER,
  "打开目录", "開啟資料夾", "Folder", "フォルダー", "폴더 열기", "Dossier", "Ordner", "Carpeta", "Thư mục")
X(D_IN_TRANS,
  "在划词翻译弹窗和翻译窗口中自动附加离线词典结果", "在劃詞翻譯彈窗和翻譯視窗中自動附加離線詞典結果",
  "Auto-attach offline dictionary results in translation popup & window",
  "翻訳ポップアップ・ウィンドウにオフライン辞書結果を自動表示",
  "번역 팝업 및 번역 창에 오프라인 사전 결과 자동 포함",
  "Inclure le dictionnaire hors ligne dans les fenêtres de traduction",
  "Offline-Wörterbuch automatisch in Übersetzungen anzeigen",
  "Mostrar diccionario sin conexión en traducciones",
  "Tự động kèm kết quả từ điển ngoại tuyến khi dịch nhanh")
X(D_LOADING,
  "正在加载词典插件商店…", "正在載入詞典外掛商店…", "Loading dictionary plugin catalog…",
  "辞書プラグインカタログを読み込み中…", "사전 플러그인 목록을 불러오는 중…",
  "Chargement du catalogue de dictionnaires…", "Lade Wörterbuch-Katalog…",
  "Cargando catálogo de diccionarios…", "Đang tải danh mục kho plugin từ điển…")
X(D_STORE_READY,
  "词典商店已同步，勾选复选框可启用或停用已安装的词典。", "詞典商店已同步，勾選核取方塊可啟用或停用已安裝的詞典。",
  "Catalog ready. Tick installed dictionaries to enable/disable them.",
  "カタログ取得済み。チェックボックスで導入済み辞書の有効/無効を切替できます。",
  "목록을 불러왔습니다. 체크박스로 설치된 사전을 켜거나 끌 수 있습니다.",
  "Catalogue prêt. Cochez les dictionnaires installés pour les activer/désactiver.",
  "Katalog geladen. Haken aktivieren oder deaktivieren installierte Wörterbücher.",
  "Catálogo listo. Marca o desmarca los diccionarios instalados.",
  "Kho plugin sẵn sàng. Tích chọn các gói đã cài để bật hoặc tắt khi tra cứu.")
X(D_STORE_LOCAL,
  "已从本地词典仓库 (dict-store) 加载插件目录。", "已從本機詞典倉庫 (dict-store) 載入外掛目錄。",
  "Loaded catalog from local dictionary store (dict-store).",
  "ローカルの辞書ストア (dict-store) からカタログを読み込みました。",
  "로컬 사전 저장소(dict-store)에서 목록을 불러왔습니다.",
  "Catalogue chargé depuis le dépôt local (dict-store).",
  "Katalog aus lokalem Speicher (dict-store) geladen.",
  "Catálogo cargado desde el almacén local (dict-store).",
  "Đã tải danh mục từ kho từ điển cục bộ (dict-store).")
X(D_STORE_OFFLINE,
  "无法连接在线词典商店，仅显示本地已安装词典。", "無法連線線上詞典商店，僅顯示本機已安裝詞典。",
  "Cannot reach online plugin store; showing locally installed packs only.",
  "オンラインストアに接続できません。導入済みのローカル辞書のみ表示しています。",
  "온라인 저장소에 연결할 수 없어 로컬에 설치된 사전만 표시합니다.",
  "Boutique en ligne inaccessible ; seuls les dictionnaires locaux sont affichés.",
  "Online-Store nicht erreichbar; nur lokale Pakete werden angezeigt.",
  "No se pudo conectar a la tienda; solo se muestran los diccionarios locales.",
  "Không kết nối được kho trực tuyến; đang hiển thị các gói đã cài cục bộ.")
X(D_IMPORT_FILTER,
  "sniplite 词典 (*.sldict;*.tsv;*.txt)", "sniplite 詞典 (*.sldict;*.tsv;*.txt)",
  "sniplite dictionary (*.sldict;*.tsv;*.txt)", "sniplite 辞書 (*.sldict;*.tsv;*.txt)",
  "sniplite 사전 (*.sldict;*.tsv;*.txt)", "Dictionnaire sniplite (*.sldict;*.tsv;*.txt)",
  "sniplite-Wörterbuch (*.sldict;*.tsv;*.txt)", "Diccionario sniplite (*.sldict;*.tsv;*.txt)",
  "Từ điển sniplite (*.sldict;*.tsv;*.txt)")
X(D_IMPORT_OK,
  "已导入词典插件。", "已匯入詞典外掛。", "Dictionary plugin imported.",
  "辞書プラグインをインポートしました。", "사전 플러그인을 가져왔습니다.",
  "Plugin de dictionnaire importé.", "Wörterbuch-Plugin importiert.",
  "Plugin de diccionario importado.", "Đã nhập gói từ điển thành công.")
X(D_IMPORT_BAD,
  "文件格式无效（需为有效的 .sldict 或带制表符的 UTF-8 .tsv 文件）。", "檔案格式無效（需為有效的 .sldict 或含 Tab 分隔的 UTF-8 .tsv 檔）。",
  "Invalid dictionary file (expected valid .sldict or tab-separated UTF-8 .tsv).",
  "無効な辞書ファイルです（有効な .sldict またはタブ区切り UTF-8 .tsv が必要です）。",
  "유효하지 않은 사전 파일입니다 (.sldict 또는 탭 구분 UTF-8 .tsv 필요).",
  "Fichier invalide (.sldict valide ou .tsv UTF-8 requis).",
  "Ungültige Datei (gültige .sldict- oder UTF-8-.tsv-Datei erforderlich).",
  "Archivo no válido (se requiere .sldict válido o .tsv UTF-8).",
  "Tệp không hợp lệ (cần tệp .sldict chuẩn hoặc tệp UTF-8 .tsv phân tách bằng Tab).")

/* ---- Screen recorder & video editor (record.c, rec_edit.c) ---- */
X(REC_TITLE,
  "sniplite 录屏", "sniplite 錄影", "sniplite Recorder", "sniplite 録画", "sniplite 녹화",
  "Enregistreur sniplite", "sniplite-Aufnahme", "Grabador sniplite", "Quay màn hình sniplite")
X(REC_FPS_SHORT,
  "帧率:", "幀率:", "FPS:", "FPS:", "FPS:", "IPS :", "FPS:", "FPS:", "FPS:")
X(REC_OPEN_LAUNCHER,
  "打开录屏面板…", "開啟錄影面板…", "Open recorder…", "録画パネルを開く…", "녹화 창 열기…",
  "Ouvrir l'enregistreur…", "Aufnahme öffnen…", "Abrir grabador…", "Mở bảng quay…")
X(REC_EDITOR_TITLE,
  "sniplite 录屏编辑器", "sniplite 錄影編輯器", "sniplite Video Editor",
  "sniplite 録画エディター", "sniplite 녹화 편집기", "Éditeur vidéo sniplite", "sniplite-Videoeditor",
  "Editor de video sniplite", "Trình chỉnh sửa video sniplite")
X(REC_SRC_LABEL,
  "录制区域", "錄製區域", "Source", "録画対象", "녹화 대상", "Source", "Quelle", "Origen", "Nguồn quay")
X(REC_SRC_AREA,
  "框选屏幕区域", "框選螢幕區域", "Select area", "範囲を選択", "영역 선택", "Sélectionner zone", "Bereich wählen", "Seleccionar área", "Chọn vùng trên màn hình")
X(REC_SRC_FULL,
  "整个屏幕", "整個螢幕", "Full screen", "全画面", "전체 화면", "Plein écran", "Vollbild", "Pantalla completa", "Toàn màn hình (chứa chuột)")
X(REC_SRC_WIN,
  "指定窗口:", "指定視窗:", "Window:", "ウィンドウ:", "창:", "Fenêtre :", "Fenster:", "Ventana:", "Cửa sổ cụ thể:")
X(REC_FPS_LABEL,
  "帧率", "幀率", "Frame rate", "フレームレート", "프레임 속도", "Images/s", "Bildrate", "FPS", "Tốc độ khung hình")
X(REC_SYS_AUDIO,
  "录制系统声音", "錄製系統聲音", "Record system audio", "システム音声を録音", "시스템 오디오 녹음",
  "Audio système", "Systemaudio", "Audio del sistema", "Ghi âm thanh hệ thống")
X(REC_MIC,
  "录制麦克风", "錄製麥克風", "Record microphone", "マイクを録音", "마이크 녹음",
  "Microphone", "Mikrofon", "Micrófono", "Ghi micro")
X(REC_AUTO_ZOOM,
  "点击时自动缩放", "點擊時自動縮放", "Auto-zoom on click", "クリック時に自動ズーム", "클릭 시 자동 줌",
  "Zoom auto au clic", "Auto-Zoom bei Klick", "Zoom auto al clic", "Tự động zoom khi bấm chuột")
X(REC_KEYS_OPT,
  "显示快捷键字幕", "顯示快速鍵字幕", "Show shortcut captions", "ショートカットを表示", "단축키 자막 표시",
  "Afficher les raccourcis", "Tastenkürzel anzeigen", "Mostrar atajos", "Hiển thị phím tắt khi bấm")
X(REC_START_BTN,
  "开始录制", "開始錄製", "Start recording", "録画開始", "녹화 시작", "Démarrer", "Aufnahme starten", "Grabar", "Bắt đầu quay")
X(REC_STOP_BTN,
  "停止", "停止", "Stop", "停止", "중지", "Arrêter", "Stopp", "Detener", "Dừng")
X(REC_PAUSE_BTN,
  "暂停", "暫停", "Pause", "一時停止", "일시정지", "Pause", "Pause", "Pausar", "Tạm dừng")
X(REC_RESUME_BTN,
  "继续", "繼續", "Resume", "再開", "재개", "Reprendre", "Fortsetzen", "Reanudar", "Tiếp tục")
X(REC_DISCARD_BTN,
  "放弃", "放棄", "Discard", "破棄", "삭제", "Annuler", "Verwerfen", "Descartar", "Hủy")
X(REC_BUSY,
  "正在录制中\n", "正在錄製中\n", "Already recording\n", "録画中です\n", "이미 녹화 중입니다\n",
  "Enregistrement en cours\n", "Aufnahme läuft bereits\n", "Grabación en curso\n", "Đang có phiên quay màn hình chạy\n")
X(REC_STARTED,
  "已开始录屏\n", "已開始錄影\n", "Recording started\n", "録画を開始しました\n", "녹화를 시작했습니다\n",
  "Enregistrement démarré\n", "Aufnahme gestartet\n", "Grabación iniciada\n", "Đã bắt đầu quay màn hình\n")
X(REC_STOPPED,
  "已停止录屏\n", "已停止錄影\n", "Recording stopped\n", "録画を停止しました\n", "녹화를 중지했습니다\n",
  "Enregistrement arrêté\n", "Aufnahme gestoppt\n", "Grabación detenida\n", "Đã dừng quay màn hình\n")
X(REC_NOT_ACTIVE,
  "当前没有正在进行的录屏\n", "目前沒有正在進行的錄影\n", "No recording in progress\n", "録画は行われていません\n", "진행 중인 녹화가 없습니다\n",
  "Aucun enregistrement en cours\n", "Keine Aufnahme aktiv\n", "No hay grabación en curso\n", "Không có phiên quay màn hình nào đang chạy\n")
X(REC_NO_MF,
  "无法初始化 Windows Media Foundation 编码器\n", "無法初始化 Windows Media Foundation 編碼器\n",
  "Cannot initialize Windows Media Foundation encoder\n", "Media Foundation エンコーダーを初期化できません\n",
  "Windows Media Foundation 인코더를 초기화할 수 없습니다\n", "Impossible d'initialiser Media Foundation\n",
  "Media Foundation-Encoder konnte nicht initialisiert werden\n", "No se pudo iniciar Media Foundation\n",
  "Không thể khởi tạo bộ mã hóa Media Foundation MP4\n")
X(REC_ED_ZOOM_GRP,
  "自动缩放与光标", "自動縮放與游標", "Zoom & Cursor", "ズームとカーソル", "줌 및 커서",
  "Zoom & Curseur", "Zoom & Mauszeiger", "Zoom y cursor", "Zoom tự động & Con trỏ")
X(REC_ED_DEPTH,
  "缩放倍率", "縮放倍率", "Zoom depth", "ズーム倍率", "확대 배율", "Profondeur", "Zoom-Stärke", "Nivel de zoom", "Độ sâu zoom")
X(REC_ED_BLUR,
  "动态模糊 (Motion Blur)", "動態模糊 (Motion Blur)", "Motion blur", "モーションブラー", "모션 블러",
  "Flou de mouvement", "Bewegungsunschärfe", "Desenfoque mov.", "Làm mờ chuyển động (Motion Blur)")
X(REC_ED_RIPPLE,
  "点击波纹", "點擊波紋", "Click ripple", "クリック波紋", "클릭 물결", "Onde au clic", "Klick-Welle", "Onda al clic", "Hiệu ứng gợn sóng khi click")
X(REC_ED_REBUILD,
  "重新生成缩放", "重新產生縮放", "Rebuild auto-zoom", "自動ズーム再生成", "자동 줌 다시 생성",
  "Recalculer les zooms", "Auto-Zoom neu berechnen", "Recalcular zoom", "Tạo lại vùng Auto-Zoom")
X(REC_ED_MOCKUP_GRP,
  "背景与边框样式", "背景與邊框樣式", "Background & Frame", "背景とフレーム", "배경 및 프레임",
  "Arrière-plan & Cadre", "Hintergrund & Rahmen", "Fondo y marco", "Nền & Khung Mockup")
X(REC_ED_BG,
  "背景:", "背景:", "Background:", "背景:", "배경:", "Fond :", "Hintergrund:", "Fondo:", "Kiểu nền:")
X(REC_ED_ASPECT,
  "比例:", "比例:", "Aspect:", "比率:", "비율:", "Format :", "Format:", "Relación:", "Tỉ lệ:")
X(REC_ED_PAD,
  "边距:", "邊距:", "Padding:", "余白:", "여백:", "Marge :", "Abstand:", "Relleno:", "Đệm viền:")
X(REC_ED_CORNER,
  "圆角:", "圓角:", "Corners:", "角丸:", "모서리:", "Coins :", "Ecken:", "Esquinas:", "Bo góc:")
X(REC_ED_SHADOW,
  "柔和阴影", "柔和陰影", "Drop shadow", "ドロップシャドウ", "그림자", "Ombre portée", "Schlagschatten", "Sombra", "Đổ bóng mềm")
X(REC_ED_CLIPS_GRP,
  "时间轴与剪辑", "時間軸與剪輯", "Timeline & Trim", "タイムラインとトリム", "타임라인 및 자르기",
  "Montage & Coupe", "Zeitleiste & Schnitt", "Línea de tiempo", "Dòng thời gian & Cắt ghép")
X(REC_ED_ADD_ZOOM,
  "+ 在此处缩放", "+ 在此處縮放", "+ Zoom here", "+ ここにズーム", "+ 여기에 줌 추가", "+ Zoom ici", "+ Zoom hier", "+ Zoom aquí", "+ Thêm Zoom tại đây")
X(REC_ED_DEL_ZOOM,
  "删除选中缩放", "刪除選中縮放", "Delete zoom", "ズーム削除", "줌 삭제", "Suppr. zoom", "Zoom löschen", "Borrar zoom", "Xóa Zoom đang chọn")
X(REC_ED_TRIM_IN,
  "设为起点 [", "設為起點 [", "Set start [", "開始位置 [", "시작 설정 [", "Début [", "Start [", "Inicio [", "Đặt đầu Trim [")
X(REC_ED_TRIM_OUT,
  "设为终点 ]", "設為終點 ]", "Set end ]", "終了位置 ]", "끝 설정 ]", "Fin ]", "Ende ]", "Fin ]", "Đặt cuối Trim ]")
X(REC_ED_TRIM_RESET,
  "重置裁剪", "重置裁剪", "Reset trim", "トリム解除", "자르기 초기화", "Réinit. coupe", "Zurücksetzen", "Restablecer", "Bỏ Trim")
X(REC_ED_RAW_CMP,
  "原画对比", "原畫對比", "Compare raw", "元映像と比較", "원본 비교", "Voir brut", "Original", "Ver original", "Xem bản gốc")
X(REC_ED_EXPORT_RES,
  "导出画质:", "匯出畫質:", "Quality:", "画質:", "화질:", "Qualité :", "Qualität:", "Calidad:", "Chất lượng:")
X(REC_ED_EXPORT_BTN,
  "导出 MP4...", "匯出 MP4...", "Export MP4...", "MP4 書き出し...", "MP4 내보내기...", "Exporter MP4...", "MP4 exportieren...", "Exportar MP4...", "Xuất MP4...")
X(REC_ED_EXPORTING,
  "正在导出 %d%%...", "正在匯出 %d%%...", "Exporting %d%%...", "書き出し中 %d%%...", "내보내는 중 %d%%...",
  "Exportation %d%%...", "Exportiere %d%%...", "Exportando %d%%...", "Đang xuất %d%%...")
X(REC_ED_DONE,
  "已导出: %s", "已匯出: %s", "Exported: %s", "書き出し完了: %s", "내보내기 완료: %s",
  "Exporté : %s", "Exportiert: %s", "Exportado: %s", "Đã xuất MP4: %s")
X(REC_ED_OPEN_FOLDER,
  "打开文件夹", "開啟資料夾", "Open folder", "フォルダーを開く", "폴더 열기", "Ouvrir dossier", "Ordner öffnen", "Abrir carpeta", "Mở thư mục")
X(REC_ED_PLAY_MP4,
  "播放视频", "播放影片", "Play video", "動画を再生", "동영상 재생", "Lire vidéo", "Abspielen", "Reproducir", "Mở video")
X(REC_ED_CANCEL,
  "取消导出", "取消匯出", "Cancel", "キャンセル", "취소", "Annuler", "Abbrechen", "Cancelar", "Hủy xuất")
X(REC_ED_SAVE_RAW,
  "保存原片...", "儲存原片...", "Save raw MP4...", "元映像を保存...", "원본 저장...", "Sauver brut...", "Original speichern...", "Guardar original...", "Lưu bản gốc...")
X(REC_ED_CLOSE_ASK,
  "尚未导出视频，确定关闭编辑器并删除临时录制文件吗？", "尚未匯出影片，確定關閉編輯器並刪除暫存錄製檔案嗎？",
  "Video not exported yet. Close editor and discard temporary recording?",
  "まだ動画を書き出していません。エディターを閉じて一時ファイルを破棄しますか？",
  "아직 동영상을 내보내지 않았습니다. 편집기를 닫고 임시 녹화를 삭제할까요?",
  "Vidéo non exportée. Fermer l'éditeur et supprimer l'enregistrement temporaire ?",
  "Video noch nicht exportiert. Editor schließen und temporäre Aufnahme verwerfen?",
  "El video no se ha exportado. ¿Cerrar y descartar la grabación temporal?",
  "Video chưa được xuất ra MP4. Bạn có chắc muốn đóng trình chỉnh sửa và xóa bản quay tạm không?")

#endif
