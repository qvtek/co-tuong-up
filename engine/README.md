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

## WebAssembly cho bản web

`wasm.cpp` + `ctu_engine.cpp` dịch bằng Emscripten thành một file JS có nhúng WASM, rồi chèn vào `index.html` (khối `wasmSrc`). Bản web chạy một luồng vì GitHub Pages không gửi được header cross-origin isolation nên không dùng được nhiều luồng.

```bash
# cài emsdk một lần: git clone https://github.com/emscripten-core/emsdk && cd emsdk && ./emsdk install latest && ./emsdk activate latest
source emsdk/emsdk_env.sh
tools/build_wasm.sh            # dịch và chèn vào index.html
tools/build_wasm.sh out.js     # chỉ dịch ra file
```

Đo trong Node: WASM khoảng 10,9 triệu thế/giây, JS khoảng 6,5 triệu; 5 giây đầu ván WASM sâu 8, JS sâu 7. Đấu 100 ván 200ms/nước: WASM 50 thắng, 48 thua, 2 hoà.

## Đồng bộ với engine JS

Engine JS trong `index.html` vẫn còn để dự phòng khi trình duyệt không chạy được WASM. Sửa thuật toán ở bên nào thì sửa luôn bên kia, rồi cho hai bản đấu nhau để chắc kết quả giống nhau (một luồng thì engine C++ phải ngang hoặc hơn bản JS).
