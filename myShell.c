#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =============== ĐỊNH NGHĨA HẰNG SỐ & MACRO KÍCH THƯỚC =============== */
#define MAX_PROCESS 64
#define MAX_ENV_PATHS 64
#define MAX_PATH_LEN 260       // Giới hạn đường dẫn Win32 chuẩn
#define MAX_COMMAND_LEN 1024   // Giới hạn chiều dài lệnh gõ
#define MAX_ARGS 32            // Giới hạn số lượng tham số truyền vào lệnh

/* =============== CẤU TRÚC DỮ LIỆU AN TOÀN BỘ NHỚ =============== */
typedef struct Process {
    PROCESS_INFORMATION pi;
    int ID;
    int is_free;
    char name;
    char status;
} Process;

typedef struct Path {
    char path_name;
    int ID;
    int is_free;
} Path;

/* Khai báo trạng thái toàn cục */
Process current_process;
Path current_path;
int running = 1;
int is_foreground_mode = 0;
int foreground_id = -1;
int process_count = 0;
int path_count = 0;

/* =============== CÁC HÀM TIỆN ÍCH HỆ THỐNG TỆP WIN32 NATIVE =============== */
// Kiểm tra thư mục không sử dụng <dirent.h> POSIX
BOOL DirectoryExists(LPCSTR szPath) {
    DWORD dwAttrib = GetFileAttributesA(szPath);
    return (dwAttrib!= INVALID_FILE_ATTRIBUTES && (dwAttrib & FILE_ATTRIBUTE_DIRECTORY));
}

// Thêm đường dẫn vào biến môi trường một cách an toàn
void addPath(char* path_name) {
    if (path_count >= MAX_ENV_PATHS) {
        printf("Hệ thống: Đạt giới hạn đường dẫn tối đa.\n");
        return;
    }
    if (!DirectoryExists(path_name)) {
        printf("Hệ thống: Đường dẫn %s không tồn tại.\n", path_name);
        return;
    }
    // Tìm khe trống trong danh sách Path
    for (int i = 0; i < MAX_ENV_PATHS; i++) {
        if (current_path[i].is_free) {
            strncpy(current_path[i].path_name, path_name, MAX_PATH_LEN - 1);
            current_path[i].path_name = '\0';
            current_path[i].is_free = 0;
            current_path[i].ID = i;
            path_count++;
            printf("Đã thêm đường dẫn môi trường: %s (ID: %d)\n", path_name, i);
            return;
        }
    }
}

// Tái cấu trúc hàm hiển thị tập tin sử dụng FindFirstFileA
void listDir(char* path_name, int only_executable) {
    WIN32_FIND_DATAA findFileData;
    HANDLE hFind;
    char search_path;

    if (only_executable) {
        snprintf(search_path, sizeof(search_path), "%s\\*.exe", path_name);
    } else {
        snprintf(search_path, sizeof(search_path), "%s\\*.*", path_name);
    }

    hFind = FindFirstFileA(search_path, &findFileData);
    if (hFind == INVALID_HANDLE_VALUE) {
        printf("Hệ thống: Không thể mở hoặc thư mục trống: %s\n", path_name);
        return;
    }

    printf("Danh sách tệp tin trong %s:\n", path_name);
    do {
        if (strcmp(findFileData.cFileName, ".")!= 0 && strcmp(findFileData.cFileName, "..")!= 0) {
            printf("  %s\n", findFileData.cFileName);
        }
    } while (FindNextFileA(hFind, &findFileData)!= 0);
    FindClose(hFind);
}

/* =============== XỬ LÝ TIẾN TRÌNH WIN32 =============== */
// Thu dọn tiến trình thây ma độc lập với hàm Kill
void check_process() {
    for (int i = 0; i < MAX_PROCESS; i++) {
        if (!current_process[i].is_free) {
            DWORD exitCode;
            if (GetExitCodeProcess(current_process[i].pi.hProcess, &exitCode)) {
                if (exitCode!= STILL_ACTIVE) {
                    CloseHandle(current_process[i].pi.hProcess);
                    CloseHandle(current_process[i].pi.hThread);
                    current_process[i].is_free = 1;
                    process_count--;
                    printf("\n Tiến trình %s (ID: %d) đã tự động kết thúc.\n", current_process[i].name, current_process[i].ID);
                }
            }
        }
    }
}

// Xử lý chạy chương trình mới
void runProgram(char* program_name, char* parameter_string, int is_foreground) {
    if (process_count >= MAX_PROCESS) {
        printf("Lỗi: Quá số lượng tiến trình tối đa hệ thống.\n");
        return;
    }

    STARTUPINFOA si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));

    // Bộ đệm cho tham số (lpCommandLine cần có khả năng ghi được)
    char cmd_buffer;
    snprintf(cmd_buffer, sizeof(cmd_buffer), "%s %s", program_name, parameter_string!= NULL? parameter_string : "");

    // Cố gắng chạy theo đường dẫn hiện tại hoặc absolute path
    int success = CreateProcessA(NULL, cmd_buffer, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);
    
    // Nếu thất bại, tiến hành rà soát biến môi trường Path
    if (!success) {
        for (int i = 0; i < MAX_ENV_PATHS; i++) {
            if (!current_path[i].is_free) {
                char env_cmd_buffer;
                snprintf(env_cmd_buffer, sizeof(env_cmd_buffer), "%s\\%s %s", current_path[i].path_name, program_name, parameter_string!= NULL? parameter_string : "");
                
                success = CreateProcessA(NULL, env_cmd_buffer, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi);
                if (success) break;
            }
        }
    }

    if (!success) {
        printf("Hệ thống: Không thể khởi chạy '%s'. Mã lỗi hệ thống: %lu\n", program_name, GetLastError());
        return;
    }

    // Tìm khe lưu trữ thông tin tiến trình
    for (int i = 0; i < MAX_PROCESS; i++) {
        if (current_process[i].is_free) {
            current_process[i].pi = pi;
            current_process[i].ID = i;
            current_process[i].is_free = 0;
            strncpy(current_process[i].name, program_name, MAX_PATH_LEN - 1);
            strcpy(current_process[i].status, "Running");
            process_count++;

            printf(" Đã khởi chạy tiến trình PID %lu với Shell ID %d.\n", pi.dwProcessId, i);

            if (is_foreground) {
                foreground_id = i;
                is_foreground_mode = 1;
                
                // Giải pháp chống bế tắc Deadlock, thay thế INFINITE
                while (WaitForSingleObject(pi.hProcess, 100) == WAIT_TIMEOUT) {
                    if (!is_foreground_mode) break; // Thoát nếu nhận được cờ ngắt
                }
                is_foreground_mode = 0;
                foreground_id = -1;
            }
            break;
        }
    }
}

// Chức năng diệt tiến trình cưỡng bức
void killProgram(int process_ID) {
    if (process_ID < 0 || process_ID >= MAX_PROCESS || current_process.is_free) {
        printf("Lỗi: ID tiến trình %d không hợp lệ hoặc không hoạt động.\n", process_ID);
        return;
    }
    TerminateProcess(current_process.pi.hProcess, 0);
    CloseHandle(current_process.pi.hProcess);
    CloseHandle(current_process.pi.hThread);
    current_process.is_free = 1;
    process_count--;
    printf("Hệ thống: Đã buộc dừng tiến trình ID %d.\n", process_ID);
}

/* =============== PHÂN TÍCH CÚ PHÁP VÀ ĐIỀU HƯỚNG =============== */
void handleCommandLine(char* command) {
    // Tiền xử lý: Cắt đuôi \r\n
    command[strcspn(command, "\r\n")] = 0;
    if (strlen(command) == 0) return;

    char* args;
    int argc = 0;

    // Phân tích Tokenizer hỗ trợ ngoặc kép an toàn
    char* ptr = command;
    int in_quotes = 0;
    
    while (*ptr!= '\0' && argc < MAX_ARGS - 1) {
        while (*ptr == ' ' &&!in_quotes) {
            *ptr = '\0';
            ptr++;
        }
        if (*ptr == '\0') break;

        if (*ptr == '"') {
            in_quotes =!in_quotes;
            ptr++; // Bỏ qua dấu nháy
        }
        args[argc++] = ptr;

        while (*ptr!= '\0' && (in_quotes || *ptr!= ' ')) {
            if (*ptr == '"') {
                *ptr = '\0'; // Xóa ngoặc kép đuôi
                in_quotes = 0;
            }
            ptr++;
        }
    }
    args[argc] = NULL; // Kết thúc bằng NULL

    // Cấu trúc điều hướng lệnh
    if (strcmp(args, "exit") == 0) {
        printf("Đang tiến hành tiêu hủy tài nguyên trước khi thoát...\n");
        for (int i = 0; i < MAX_PROCESS; i++) {
            if (!current_process[i].is_free) killProgram(i);
        }
        running = 0;
    } 
    else if (strcmp(args, "run") == 0) {
        if (argc < 2) {
            printf("Sử dụng: run <program> [arguments][f|b]\n");
            return;
        }
        int is_fg = 0;
        char parameters = "";
        
        // Kiểm tra cờ Foreground "f" ở cuối
        if (strcmp(args[argc - 1], "f") == 0) {
            is_fg = 1;
            argc--;
        } else if (strcmp(args[argc - 1], "b") == 0) {
            argc--; // Cờ ngầm định background
        }
        
        // Nối các biến argument lại với nhau an toàn
        for(int i = 2; i < argc; i++) {
            strncat(parameters, args[i], MAX_COMMAND_LEN - strlen(parameters) - 2);
            strcat(parameters, " ");
        }
        runProgram(args, parameters, is_fg);
    }
    else if (strcmp(args, "dir") == 0) {
        char* path = (argc > 1)? args : ".";
        listDir(path, 0); // Có thể tối ưu truyền tham số filter sau
    }
    else if (strcmp(args, "kill") == 0) {
        if (argc < 2) { printf("Sử dụng: kill <ID>\n"); return; }
        killProgram(atoi(args));
    }
    else if (strcmp(args, "addpath") == 0) {
        if (argc < 2) { printf("Sử dụng: addpath <thư mục>\n"); return; }
        addPath(args);
    }
    else if (strcmp(args, "cd") == 0) {
        if (argc < 2) { printf("Sử dụng: cd <thư mục>\n"); return; }
        if (!SetCurrentDirectoryA(args)) {
            printf("Lỗi: Không tìm thấy thư mục đích.\n");
        }
    }
    else {
        printf("Hệ thống: Lệnh '%s' không tồn tại. Gõ 'help' để xem hỗ trợ.\n", args);
    }
}

/* =============== HÀM KHỞI TẠO VÀ LUỒNG CHÍNH =============== */
// Đăng ký Callback lắng nghe tín hiệu CTRL+C ngắt tiến trình chạy nổi
BOOL WINAPI CtrlHandler(DWORD fdwCtrlType) {
    if (fdwCtrlType == CTRL_C_EVENT) {
        if (is_foreground_mode && foreground_id!= -1) {
            printf("\n[Nhận ngắt hệ thống] Hủy bỏ tiến trình Foreground ID: %d\n", foreground_id);
            killProgram(foreground_id);
            is_foreground_mode = 0;
            foreground_id = -1;
        }
        return TRUE; // Chặn Windows thoát thẳng shell
    }
    return FALSE;
}

int main() {
    printf("=========================================\n");
    printf("   Trình Giao Tiếp Hệ Thống Tiên Tiến    \n");
    printf("=========================================\n\n");
    
    // Thiết lập hệ thống
    SetConsoleCtrlHandler(CtrlHandler, TRUE);
    for (int i = 0; i < MAX_PROCESS; i++) current_process[i].is_free = 1;
    for (int i = 0; i < MAX_ENV_PATHS; i++) current_path[i].is_free = 1;
    
    char command_buffer;
    char cwd;

    // Vòng lặp Read-Evaluate-Print Loop (REPL)
    while (running) {
        check_process(); // Thu dọn các luồng rác tự động
        
        GetCurrentDirectoryA(MAX_PATH_LEN, cwd);
        printf("\n%s> ", cwd);
        
        if (fgets(command_buffer, sizeof(command_buffer), stdin)!= NULL) {
            handleCommandLine(command_buffer);
        }
    }
    return 0;
}