                                            myShell: Advanced Win32 System CLI

📖 Giới Thiệu (Overview)
    myShell là một trình giao tiếp dòng lệnh (Command Line Interface - CLI) tùy chỉnh được phát triển hoàn toàn bằng ngôn ngữ C, tương tác trực tiếp với các hạt nhân hệ điều hành Windows (Native Win32 API). Dự án này mô phỏng các hoạt động cốt lõi của một hệ điều hành, bao gồm điều hướng hệ thống tệp, quản lý vòng đời tiến trình đa luồng, và phân tích cú pháp lệnh (lexical parsing).

✨ Tính Năng Nổi Bật (Key Features)

    ⚙️ Quản lý Tiến Trình (Process Management): Khởi tạo và kiểm soát các tiến trình con bằng cấu trúc CreateProcessA. Hỗ trợ chạy các tiến trình độc lập (background) hoặc chặn luồng chính để chờ tiến trình con hoàn thành (foreground) bằng cơ chế chống bế tắc (deadlock prevention).

    🌐 Quản lý Môi Trường (Environment Variables): Cho phép người dùng thêm, xóa và định tuyến các đường dẫn hệ thống tĩnh.

    📂 Hệ Thống Tệp Native Win32: Sử dụng hàm GetFileAttributesA để truy vấn cấu trúc dữ liệu tệp tin cực nhanh và luồng FindFirstFileA để liệt kê tệp, loại bỏ hoàn toàn sự phụ thuộc vào thư viện POSIX.

    🧠 Phân Tích Cú Pháp Động (Dynamic Tokenization): Hỗ trợ truyền không giới hạn các tham số dòng lệnh và tự động nhóm các chuỗi văn bản nằm trong dấu ngoặc kép.

    🚀 Điểm Nhấn Kỹ Thuật (Technical Highlights)
    * Ngăn chặn Access Violation: Tham số dòng lệnh được tái cấu trúc thành một bộ đệm có thể ghi (writable buffer) trên ngăn xếp, tuân thủ nghiêm ngặt đặc tả của Windows kernel.

    * Thu Dọn Tiến Trình Tự Động (Automatic Process Reaping): Triển khai cơ chế vòng lặp giải phóng tài nguyên, chủ động truy vấn mã thoát và đóng các luồng tay cầm (CloseHandle), ngăn ngừa rò rỉ bộ nhớ.

    * Xử Lý Ngắt Hệ Thống (Signal Handling): Sử dụng SetConsoleCtrlHandler để đăng ký một luồng độc lập đón nhận sự kiện ngắt CTRL+C an toàn.

🛠️ Hướng Dẫn Biên Dịch (Build Instructions)
    Dự án có thể được biên dịch mượt mà bằng trình biên dịch GCC (MinGW) hoặc MSVC:bash
    gcc myShell.c -o myShell.exe -Wall


## 💻 Hướng Dẫn Sử Dụng (Usage)
Khởi chạy `myShell.exe` và sử dụng các lệnh sau:
* `run <chương_trình> [tham_số][f|b]`: Khởi chạy chương trình (f = Foreground, b = Background).
* `dir <đường_dẫn>`: Liệt kê tệp tin và thư mục con.
* `addpath <thư_mục>`: Thêm đường dẫn vào biến môi trường.
* `kill <ID>`: Buộc dừng một tiến trình.