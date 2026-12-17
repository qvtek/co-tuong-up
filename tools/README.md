# Công cụ tạo sổ khai cuộc

Sổ khai cuộc là kết quả engine phân tích sâu các thế cờ đầu ván, không phải thống kê ván tự đánh.

1. `python3 tools/extract_engine.py index.html tools/eng.js` để tách engine ra module Node.
2. Trong thư mục `tools/`, chạy từng tầng, mỗi tầng chia cho 2 tiến trình (2 nhân CPU):
   - `node tree.js 0 0 1 && node merge.js 0`: thế cờ khởi đầu, nghĩ 60 giây.
   - `node tree.js 1 0 2 & node tree.js 1 1 2; wait; node merge.js 1`: các nước tốt nhất của Đỏ (lệch tối đa 1.5 Tốt, lấy 3 nước) nhân với 6 kiểu lật quân, mỗi thế 25 giây.
   - `node tree.js 2 0 2 & node tree.js 2 1 2; wait; node merge.js 2`: 2 nước trả lời tốt nhất của Đen (lệch tối đa 0.4 Tốt) nhân với kiểu lật quân, mỗi thế 12 giây.
3. `node build_book.js ../index.html stage0.json stage1.json stage2.json` để thay nội dung giữa các dấu `/*BOOK*/`. Thế cờ đối xứng trái phải được thêm tự động.

Mỗi mục trong sổ là `[nước, điểm]`, điểm tính cho bên đang đi (1 Tốt = 10). Ở mức Khó và Cao thủ, máy chọn ngẫu nhiên trong các nước của sổ lệch không quá `book` điểm so với nước tốt nhất (xem `LEVELS`).
