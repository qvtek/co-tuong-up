# Công cụ tạo sổ khai cuộc

Sổ khai cuộc là kết quả engine phân tích sâu các thế cờ đầu ván, không phải thống kê ván tự đánh.

1. `python3 tools/extract_engine.py index.html tools/eng.js` để tách engine ra module Node.
2. Trong thư mục `tools/`, chạy từng tầng, mỗi tầng chia cho 2 tiến trình (2 nhân CPU):
   - `node tree.js 0 0 1 && node merge.js 0`: thế cờ khởi đầu, nghĩ 60 giây.
   - `node tree.js 1 0 2 & node tree.js 1 1 2; wait; node merge.js 1`: các nước tốt nhất của Đỏ (lệch tối đa 1.5 Tốt, lấy 3 nước) nhân với 6 kiểu lật quân, mỗi thế 25 giây.
   - `node tree.js 2 0 2 & node tree.js 2 1 2; wait; node merge.js 2`: 2 nước trả lời tốt nhất của Đen (lệch tối đa 0.4 Tốt) nhân với kiểu lật quân, mỗi thế 12 giây.
3. `node build_book.js ../index.html stage0.json stage1.json stage2.json` để thay nội dung giữa các dấu `/*BOOK*/`. Thế cờ đối xứng trái phải được thêm tự động.

Mỗi mục trong sổ là `[nước, điểm]`, điểm tính cho bên đang đi (1 Tốt = 10). Ở mức Khó và Cao thủ, máy chọn ngẫu nhiên trong các nước của sổ lệch không quá `book` điểm so với nước tốt nhất (xem `LEVELS`).

## Kiểm tra bằng ván đấu thật

Điểm engine tự chấm ở đầu ván không đáng tin (bản cũ chấm Pháo tiến 4 hơn hẳn 2 Tốt, đánh ra thì ngang). Nên kiểm bằng ván đấu:

- `node match.js A.js B.js <ms mỗi nước> <số giây> out.jsonl` rồi `python3 otally.py`-kiểu tally: hai bản engine đánh với nhau, mỗi bộ xáo quân đánh 2 ván đổi màu. Ván xử thắng khi một bên hơn từ 1 Xe trở lên suốt 6 nước.
- `node openings.js eng.js eng2.js <ms> <số giây> out.jsonl` rồi `python3 otally.py 'out*.jsonl'`: cùng một bộ xáo quân, ép Đỏ mở bằng từng nước trong danh sách `OPEN`, so tỉ lệ thắng.
- Ngày 17/12: 55 bộ quân, 300–400 ms mỗi nước. Tốt 3 tiến 1: 55%, Tốt 5 tiến 1: 54%, Pháo tiến 3: 50%, Pháo tiến 4: 48%, Tốt 7 tiến 1: 41%. Sai số khoảng ±7%, nên coi như ngang nhau. Thế khởi đầu trong sổ được sửa tay thành 7 nước này (cả bản đối xứng), điểm bằng 0, máy bốc ngẫu nhiên.
- Hai cách sửa engine đã thử và đều thua bản cũ: chia bài ngẫu nhiên cho quân úp rồi tính như cờ thường (5–57), cho quân lật trong lúc tính một mặt cố định theo hash (10–62). Bản cũ đánh với chính nó ra 11–13, nên cách đo không sai.

## Đấu engine theo luật đầy đủ (`selfplay.js`)

- `node selfplay.js A.js B.js <số ván> <ms mỗi nước> <seed>`: đánh tới khi chiếu bí, hết nước, lặp 3 lần (xử chiếu dai đúng luật) hoặc 300 nước thì hoà. Chạy 4 tiến trình với seed khác nhau rồi cộng lại.
- Ngày 17/12, engine viết lại (bảng tính sẵn, PVS, LMR, bỏ sớm khi lật quân): 100 ms mỗi nước thắng bản cũ 65%, 500 ms thắng 33–12 hoà 3, nhanh gấp khoảng 12 lần. Thắng bản có `flipTy` (lật quân trong cây theo hash) 88–11, nên bản đó bị thay luôn. Thử thêm an toàn tướng theo lực tấn công của đối phương thì thua 47%, nên bỏ.
- Ngày 17/12, thử cho quân vừa lật trong cây tính lấy từng mặt có thể lật ra rồi tính trung bình theo `pool` (như ở gốc), thay cho quân `UNK` đứng yên. Đều thua bản đang dùng: tối đa 1 lần mỗi nhánh khi còn ≥4 tầng thì 35–59 (200 ms) và 11–27 (1 giây); khi còn ≥3 tầng thì 26–69; chỉ ở nước trả lời ngay sau gốc thì 45–52. Lý do: mỗi lần lật nhân nhánh lên khoảng 6, mất 3–4 tầng độ sâu, mà độ sâu đáng hơn. Cùng với kết quả `flipTy` ở trên, giữ quân `UNK` đứng yên.
- Ngày 17/12, engine C++ (`engine/`), cùng thuật toán: 1 luồng, 200 ms mỗi nước thắng engine JS 57–40 hoà 3. Chia nước gốc cho 4 luồng thắng 1 luồng 19–10 hoà 1 (300 ms). Cách lazy SMP (mọi luồng cùng tính gốc, chỉ chung bảng chuyển vị) thì 4 luồng chỉ hơn 1 luồng 15–13, nên bỏ.
- Ngày 27/12/2026, thử sửa phần lật quân của Pikafish cờ úp (1 luồng, 80–150 ms mỗi nước, đấu với bản đang dùng), không cách nào hơn nên giữ nguyên: tính từng mặt lật với cửa sổ rộng 31–36 (chỉ ở gốc), 22–45 (mọi nút PV); chấm quân vừa lật theo giá thật và quân úp theo trung bình rổ quân hiện tại 60–112; thưởng hoặc phạt 50 điểm mỗi quân còn úp 38–35, 33–40; `MAXDARKTYPES` 6 hoặc 250 33–31, 40–33; sửa `memset(DarkPieces)` làm lệch Đỏ/Đen 39–31, gộp với `MAXDARKTYPES` 250 thì 148–175. Bốc ngẫu nhiên 8 nước đầu không làm yếu đi: 32–32.
- Cùng ngày: Pikafish 2 luồng thắng 1 luồng 100–49 (80 ms). Pikafish thắng engine C++ 15–10 ở 1 giây mỗi nước, 1 luồng.

## Thử app

- `thu-app.js`: bấm thử trang như đang chạy trong app, với Pikafish và engine C++ thật, kể cả lúc Pikafish chết, treo hay không có. Dịch Pikafish cờ úp trên Linux: lấy commit trong `engine/PIKAFISH`, áp `engine/pikafish-jieqi.patch`, vào `src` chạy `make build ARCH=x86-64-avx2`, ra file `PikaJieQi`.

```bash
node tools/thu-app.js <PikaJieQi> engine/build/ctu-engine
```

- `thu-android.sh`, `thu-windows.js`: GitHub Actions chạy sau khi build, cài app lên máy ảo Android và máy Windows rồi bấm thử.
