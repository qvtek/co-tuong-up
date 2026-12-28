# CLAUDE.md: Cờ Tướng Úp

Hướng dẫn cho Claude khi làm việc trong repo này. Đọc hết trước khi sửa code.

## Dự án

- Cờ tướng úp (揭棋) chạy trên trình duyệt. Toàn bộ game nằm trong **một file `index.html`**, không có build, không có server, không có thư viện ngoài.
- Chạy trên GitHub Pages: https://qvtek.github.io/co-tuong-up/. Đẩy lên `main` là trang tự cập nhật sau khoảng 1 phút.
- Chủ repo là anh Quyên (`qvtek`). Anh nhắn tiếng Việt, xưng "tao", gọi Claude là "mày". Claude trả lời cũng xưng "tao" và gọi anh là "mày", không dùng "anh/tôi". Viết ngắn gọn, giọng tự nhiên, đừng nghe như AI.
- Danh sách tính năng cho người chơi coi nằm trong `README.md`. Thêm hay bớt tính năng thì sửa luôn file đó.
- Mã app Android là `top.qvtek.jieqi` (anh Quyên đổi ngày 28/12/2026, trước là `vn.qvtek.cotuongup`), Windows vẫn là `vn.qvtek.cotuongup`. Đổi mã thì đổi cả tên hàm trong `jni.cpp`. Mã đổi là người dùng phải gỡ app cài lại, đừng đổi nữa.
- Có thêm app Android và Windows (anh Quyên đồng ý ngày 17/12). Bản web vẫn là một file `index.html` như cũ; app dùng lại đúng file đó, chỉ thay engine JS bằng engine chạy trên máy: Pikafish cờ úp cho mức Khó, Cao thủ và Phân tích, engine C++ của repo cho mức Dễ, Vừa và để dự phòng:
  - `engine/`: engine C++ (xem `engine/README.md`). Nhận và trả cùng tin nhắn JSON với Web Worker.
  - `engine/PIKAFISH`: commit Pikafish đang dùng (nhánh `jieqi_old`, chấm điểm bằng công thức, không có mạng nơ-ron). `engine/pikafish-jieqi.patch` vá mấy chỗ đọc bộ nhớ chưa khởi tạo và ghi lố mảng (ngày 26/12/2026): không có nó thì bản arm64 chết ngay lúc tính. Đổi commit thì phải vá lại, rồi so số nút giữa các bản dịch, phải bằng nhau. `engine/build-pika-*.sh` dịch cho Android (arm64, x86_64) và Windows (AVX2, SSE4.1). Máy Android 32-bit không có bản này nên dùng engine C++.
  - Pikafish chạy thành tiến trình riêng: `Engine.java` và `engine.rs`. Trang nói chuyện UCI qua `NATIVE.pika([dòng, ...])` (null là mở engine), nhận về qua `window.__uci([...])`, `window.__uciExit()`. Phần nối là khối `PK` trong `index.html`: nhận đúng tin nhắn như Web Worker, mỗi lúc tính một thế, nước của ván chen trước phân tích, trục trặc gì thì chuyển sang engine C++. `pkPosition()` chặn thế cờ Pikafish không nhận, đừng bỏ.
  - `app/android/`: project Gradle, WebView nạp `index.html` + thư viện C++ qua JNI. Máy ở đây không build được Android, chỉ build trên GitHub Actions.
  - `app/desktop/`: app Tauri 2 (Rust), C++ biên dịch thẳng vào. Build thử trên Linux được: `cd app/desktop && npm install && npx tauri build --bundles deb`.
  - `.github/workflows/app.yml`: đẩy lên `main` hay nhánh `claude/**` là build APK và bộ cài Windows, chạy thử trên máy ảo Android (`tools/thu-android.sh`) và máy Windows (`tools/thu-windows.js`). Chỉ `main` mới đưa lên release `app-latest`.
  - Trong `index.html`, `NATIVE` / `makeWorker()` thấy `window.CtuNative` (Android) hoặc `window.__TAURI__` (Windows) thì gửi yêu cầu cho engine C++, câu trả lời về qua `window.__ctuEngine(kênh, tin)`. Không có thì dùng Web Worker như cũ.
  - Sửa thuật toán engine thì sửa cả bản JS lẫn bản C++.
  - Báo cập nhật (`checkUpdate()`): chỉ chạy trong app. Số bản = số lần chạy workflow (`github.run_number`): Android là `versionCode`, Windows là biến `CTU_BUILD` lúc build. Ghi chú của release có dòng `Bản build: N`; mở app thấy N lớn hơn bản đang cài thì hiện bảng, bấm là mở link tải APK hoặc bộ cài. Đừng xoá dòng đó trong `app.yml`. Bản web không gọi ra ngoài.

## Luật chơi (không tự ý đổi)

- Luật cờ tướng chuẩn. Ngoài Tướng, mọi quân đều xếp úp ở vị trí ban đầu và được xáo ngẫu nhiên.
- Quân úp đi theo quân gốc của ô nó đứng lúc đầu ván. Lật ra quân gì thì từ đó đi theo quân đó.
- Lật quân có 2 kiểu, chọn trong cài đặt: **Tự động** (bốc ngẫu nhiên) và **Tự chọn quân**: người chơi chọn mặt lật cho cả hai bên, kể cả khi máy đi quân úp (`aiPlay` mở bảng chọn), máy không tự chọn nữa (anh Quyên đổi ngày 18/12). Engine tính nước lật theo trung bình các mặt còn lại (`choose:false`).
- **Ăn quân úp:** bên ăn được thấy quân bị ăn là quân gì, bên bị ăn thì không thấy.
- **Chiếu dai:** lặp thế cờ 3 lần mà một bên chiếu liên tục thì bên đó thua. Lặp thường (không ai chiếu dai) thì 5 lần mới xử hoà (anh Quyên đổi ngày 17/12).
- Engine tính chiếu dai bị xử thua như bị chiếu bí ngay tại đó, nên sắp thua thì máy chống tiếp bằng biến dài nhất chứ không chiếu dai để bị xử thua.
- Trang không có khung Luật chơi (anh Quyên bỏ cho gọn, người chơi đã biết luật).

## Cấu trúc `index.html`

- `<script type="text/plain" id="engineSrc">`: mã engine JS. Lúc chạy, đoạn này được nạp thành Web Worker. Sửa engine là sửa trong khối này.
- `<script type="text/plain" id="wasmSrc">`: engine C++ dịch sang WebAssembly (một luồng, nhúng thẳng vào file), ghép chung vào Web Worker với engine JS. Nạp được WASM thì dùng WASM, không thì dùng engine JS. Phần giữa `/*WASM*/` và `/*ENDWASM*/` do `tools/build_wasm.sh` tạo, đừng sửa tay. Sửa engine C++ xong phải chạy lại script đó (cần emsdk, xem `engine/README.md`).
- `<script>` thứ hai: giao diện, luật, âm thanh, cài đặt.
- Các điểm cần biết:
  - `LEVELS`: thông số 4 mức Dễ, Vừa, Khó, Cao thủ (`time`, `maxDepth`, `noise`, `vary`, `varyPly`). `vary` dùng ở mức Khó và Cao thủ để mấy nước đầu ván mỗi ván một kiểu.
  - `cfg` + `saveCfg()`: cài đặt người chơi, lưu ở `localStorage` key `ctu-cfg`. Âm thanh lưu riêng ở key `ctu-sound`.
  - `const BOOK=/*BOOK*/{...}/*ENDBOOK*/, BOOK_GAMES=/*BOOKN*/957/*ENDBOOKN*/`: sổ khai cuộc. Giữ nguyên các dấu `/*BOOK*/`, `/*ENDBOOK*/`, `/*BOOKN*/`, `/*ENDBOOKN*/` vì script tạo sổ dựa vào đó để thay nội dung. Khoá của sổ là `fnv(encodeBoard(S).join(',') + turn)`. Máy dùng sổ để đi mấy nước đầu ở mức Khó và Cao thủ.
  - `toFen()` / `fromFen()`: FEN kiểu cờ tướng, quân úp ghi là `X` (Đỏ) hoặc `x` (Đen).
- Engine: alpha-beta đào sâu dần, PVS, aspiration window, null-move, LMR, futility, killer/history, bảng chuyển vị. Sinh nước bằng bảng tính sẵn (`RAY`, `HO`, `HA`, `KM`...), nước nằm trong mảng `MV` dùng chung, điểm thế cờ cộng dồn khi đặt/nhấc quân (`setSq`, `PMG`/`PEG`). Khoảng 5 triệu thế/giây trong Node, đầu ván nghĩ 3 giây được độ sâu 8.
- Quân úp: ở gốc, nước lật quân được tính với từng mặt có thể lật ra rồi lấy trung bình theo `pool` (kiểu tự chọn thì lấy mặt tốt nhất); trong cây tính, quân vừa lật thành quân `UNK` đứng yên, giá trị `hv`. Phát hiện lặp thế cờ khớp với luật chiếu dai (trong cây tính, lặp lần đầu là đủ xử). Chế độ phân tích gọi engine với `analyze:true, multi:3`.
- Sửa engine xong thì cho đấu với bản cũ: `tools/selfplay.js` (xem `tools/README.md`).

## Tính năng hiện có

- Máy cầm Đỏ, cầm Đen, máy tự đánh cả hai bên, hoặc tắt máy để hai người chơi chung một máy.
- 4 mức độ khó. Thời gian máy nghĩ chọn được: theo độ khó (Khó 5 giây, Cao thủ 15 giây, anh Quyên chốt ngày 27/12/2026), 1, 2, 5, 10 hoặc 20 giây.
- Phân tích 3 nước hay nhất, có điểm, các nước dự tính và mũi tên trên bàn. Có nút cho máy đi giùm một nước.
- Sắp quân, chép/dán FEN, chép biên bản.
- Tua ván: lùi, tới, đi tiếp từ một nước bất kỳ.
- Bảng đếm quân úp còn lại (`poolBar`). Bấm vào để chỉnh số quân úp (`G.adj`, áp vào `hiddenPool`/`choosePool`), engine tính xác suất lật theo số đã chỉnh. Xoay bàn. Quân hiện chữ Hán.
- Âm thanh tự tạo bằng Web Audio API, có giọng đọc "Chiếu tướng!" (không có giọng tiếng Việt thì đọc "将军"). Có 3 mức: có giọng đọc, chỉ tiếng quân, tắt.

## Sổ khai cuộc

- Sổ là kết quả engine phân tích sâu 115 thế cờ đầu ván (thế khởi đầu, nước đầu của Đỏ, nước trả lời của Đen, nhân với các kiểu lật quân), cộng bản đối xứng trái phải. Không còn dùng thống kê ván tự đánh vì ván tự đánh nhanh đi lung tung, sổ ra kém.
- Mỗi mục có dạng `[nước, điểm]`, điểm tính cho bên đang đi (1 Tốt = 10). `BOOK_GAMES` giờ là số thế cờ đã phân tích.
- Ở mức Khó và Cao thủ, máy đi theo sổ (`bookMove`), bốc ngẫu nhiên trong các nước lệch không quá `LEVELS[x].book` điểm. Kiểu lật Tự chọn thì không dùng sổ.
- Riêng thế khởi đầu: sửa tay thành 7 nước mở ngang nhau (Tốt 3/5/7 tiến 1, Pháo tiến 3, Pháo tiến 4), điểm 0, vì đánh thử 55 ván mỗi nước thì tỉ lệ thắng ngang nhau. Điểm engine tự chấm ở đầu ván không đáng tin, muốn đổi sổ thì kiểm bằng ván đấu (`tools/openings.js`).
- Script nằm trong `tools/`, cách chạy xem `tools/README.md`.

## Quy trình làm việc

1. Clone hoặc pull `main` mới nhất trước khi sửa.
2. Sửa trong `index.html`. Giữ một file, không thêm thư viện ngoài, không gọi dịch vụ bên ngoài. (Thư mục `engine/` và `app/` là phần app, không ảnh hưởng bản web.)
3. Kiểm tra cú pháp: tách từng khối `<script>` ra file `.js`, chạy `node --check` cho từng file.
4. Mở trang bằng Playwright ở cỡ màn hình điện thoại (khoảng 390×844), bấm thử tính năng vừa sửa rồi chụp màn hình coi. Phần lớn người chơi dùng điện thoại.
5. Sửa engine thì cho engine chạy thử vài thế cờ trong Node để coi có chạy không, có nhanh không.
   Sửa phần nối với Pikafish thì chạy `tools/thu-app.js` (xem `tools/README.md`).
6. Commit với tác giả `Claude <noreply@anthropic.com>`, message tiếng Việt ngắn gọn, thêm dòng `Co-Authored-By`. Đẩy lên nhánh riêng, muốn gộp vào `main` thì hỏi anh Quyên trước.
7. Báo lại cho anh Quyên ngắn gọn: đổi những gì, đã test ra sao.

## Đừng làm

- Không lấy code, engine, sổ khai cuộc, hình ảnh hay âm thanh từ app của người khác (như app cờ úp Lại Lý Huynh, Thiên Thiên Tượng Kỳ). Chỉ học ý tưởng qua ảnh chụp hay mô tả rồi tự làm lại.
- Riêng APK của LLH: không lấy engine, sổ khai cuộc, hình ảnh hay giao diện từ APK để đưa vào game. Mở APK để kiểm tra an toàn hoặc xem app xin quyền gì thì được.
- Không bỏ phần "Giới thiệu, bản quyền" trong menu và file `LICENSE`. Repo theo GPL v3 từ ngày 26/12/2026 (anh Quyên đồng ý) để kèm được Pikafish.
- Không đổi luật chơi ở trên khi chưa được anh Quyên đồng ý.
