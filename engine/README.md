# Engine C++

Engine cờ tướng úp viết bằng C++17, dùng cho app Android và app Windows. Thuật toán giống hệt engine JavaScript trong `index.html` (cùng cách mã hoá bàn cờ, cùng hàm đánh giá, cùng cách tìm), nhưng:

- nhanh hơn khoảng 2 lần trên một nhân;
- chia các nước ở gốc cho mọi nhân CPU cùng tính, dùng chung bảng chuyển vị. Máy càng nhiều nhân thì tính càng sâu.

Engine nhận và trả đúng các tin nhắn JSON mà trang gửi cho Web Worker (`{board, hist, side, pool, hv, time, ...}` → `{m, ty, depth, score, nodes}`, chế độ phân tích có thêm các dòng `{info:true, ...}`). Thêm một trường `threads` để chọn số luồng, bỏ trống là dùng hết.

## Các file

- `ctu_engine.cpp/.h`: engine.
- `ctu_capi.cpp/.h`: giao diện C cho app: `ctu_init`, `ctu_post(kênh, json)`, `ctu_stop(kênh)`, `ctu_threads()`. Mỗi lúc chạy một yêu cầu, các yêu cầu khác xếp hàng.
- `cli.cpp`: chương trình dòng lệnh, mỗi dòng vào là một yêu cầu JSON, in ra từng dòng trả lời.
- `node_engine.js`: bọc chương trình dòng lệnh thành hàm `think(d)` như engine JS, để `tools/selfplay.js` cho hai bên đấu nhau.

## Build và thử

```bash
cmake -S engine -B engine/build && cmake --build engine/build -j4
```

```bash
CTU_THREADS=1 node tools/selfplay.js engine/node_engine.js tools/eng.js 20 200 1
```

## Đồng bộ với engine JS

Bản web vẫn dùng engine JS trong `index.html`. Sửa thuật toán ở bên nào thì sửa luôn bên kia, rồi cho hai bản đấu nhau để chắc kết quả giống nhau (một luồng thì engine C++ phải ngang hoặc hơn bản JS).
