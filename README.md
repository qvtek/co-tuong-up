# Cờ Tướng Úp

Cờ tướng úp chơi ngay trên trình duyệt, chỉ một file `index.html`, không cần cài đặt.

**Chơi online:** https://qvtek.github.io/co-tuong-up/

**App Android và Windows:** https://github.com/qvtek/co-tuong-up/releases/tag/app-latest. Cùng giao diện với bản web, nhưng mức Khó, Cao thủ và Phân tích dùng Pikafish bản cờ úp chạy thẳng trên thiết bị, nên đánh mạnh hơn bản web. Mức Dễ, Vừa dùng engine C++ của repo này. Thiết bị càng mạnh thì máy càng tính sâu. Android: tải `CoTuongUp.apk` rồi mở để cài (cho phép cài từ nguồn ngoài). Windows: chạy `CoTuongUp-Windows-Setup.exe`. Có bản mới thì lúc mở app sẽ hiện thông báo, bấm vào là tải bản mới về cài đè.

- Đánh với máy: Dễ, Vừa, Khó, Cao thủ. Chỉnh được thời gian máy nghĩ
- Máy cầm Đỏ, cầm Đen, cho máy tự đánh hai bên, hoặc tắt máy để hai người chơi chung
- Khai cuộc mỗi ván một kiểu, máy không đi lặp một nước
- Phân tích: máy tính 3 nước hay nhất cho thế cờ đang hiện, có điểm và các nước dự tính, mũi tên trên bàn
- Máy đi giùm một nước khi bạn bí
- Bấm vào chỗ "Đỏ đi / Đen đi" để đổi bên tới lượt, ví dụ cho máy đi trước. Bấm Đi lại là về như cũ
- Sổ khai cuộc do máy phân tích sâu các thế cờ đầu ván; mức Khó và Cao thủ đi theo sổ
- Sắp quân: tự bày thế cờ rồi đánh tiếp hoặc phân tích
- Quét bàn cờ: trên máy tính bấm nút là chụp màn hình rồi kéo khung quanh bàn cờ, trên điện thoại thì mở camera canh bàn cờ vào khung rồi chụp. Vẫn chọn ảnh có sẵn hoặc dán ảnh (Ctrl+V) được. Máy nhận ra quân úp, quân ngửa rồi đưa vào Sắp quân để sửa lại cho đúng. Chỗ nào bạn sửa thì máy nhớ kiểu chữ đó, lần sau quét ảnh cùng app sẽ nhận đúng hơn. Ảnh chụp tivi hay bàn thật, chụp xéo, bàn nằm ngang cũng dò được lưới
- Chép FEN, dán FEN (quân úp ghi là `X`/`x`), chép biên bản
- Tua lại ván: xem từng nước cũ, đi tiếp từ một nước bất kỳ
- Lật quân tự động (ngẫu nhiên) hoặc tự chọn quân. Ở kiểu tự chọn, bạn chọn mặt lật cho cả hai bên, kể cả quân của máy, tiện nhập lại ván đánh ở chỗ khác
- Bảng đếm quân úp: bấm vào để bớt hay thêm số quân còn úp (ví dụ khi quét bàn cờ ván khác). Máy tính xác suất lật quân và nước đi theo số mới
- Ăn quân úp thì bên ăn được xem quân đó là gì, bên bị ăn thì không biết
- Cấm chiếu mãi: chiếu lặp 3 lần bị xử thua. Lặp nước mà không ai chiếu mãi thì lặp 5 lần mới xử hoà
- Máy sắp thua cũng không chiếu mãi để bị xử thua, mà chống tiếp bằng nước tốt nhất còn lại
- Âm thanh đi quân, ăn quân, chiếu tướng (có giọng đọc "Chiếu tướng!")

Máy tính nước đi ngay trên trình duyệt của bạn, không gọi tới dịch vụ nào bên ngoài. Bản web chạy engine C++ dịch sang WebAssembly, nhanh gần gấp đôi engine JS; trình duyệt cũ không chạy được WebAssembly thì tự dùng engine JS.

## Giấy phép

Phần mềm theo giấy phép GNU GPL v3, xem file `LICENSE`. App Android và Windows có kèm [Pikafish](https://github.com/official-pikafish/Pikafish) bản cờ úp (nhánh `jieqi_old`, GPL v3); commit đang dùng ghi trong `engine/PIKAFISH`, chỗ sửa là vài lỗi bộ nhớ, ghi trong `engine/pikafish-jieqi.patch`, cách dịch nằm trong `engine/build-pika-android.sh` và `engine/build-pika-windows.sh`.
