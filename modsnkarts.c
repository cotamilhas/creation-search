#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>
#include <direct.h>
#include <io.h>

#define CONFIG_FILE "config2.txt"
#define MAX_PATH_LEN 512

void copy_file(const char *src, const char *dest_dir) {
    const char *filename = strrchr(src, '\\');
    if (!filename) filename = src;
    else filename++;
    
    char dest_path[MAX_PATH_LEN];
    snprintf(dest_path, sizeof(dest_path), "%s\\%s", dest_dir, filename);
    
    _mkdir(dest_dir);
    
    if (!CopyFileA(src, dest_path, FALSE)) {
        printf("    [!] Failed to copy: %s (Error: %ld)\n", src, GetLastError());
    } else {
        printf("    [>] Copied: %s\n", filename);
    }
}

void str_tolower(char *str) {
    for (; *str; ++str) *str = tolower((unsigned char)*str);
}

int main(void) {
    char folder[MAX_PATH_LEN] = {0};
    char searchFor[128];
    FILE *cfg;

    cfg = fopen(CONFIG_FILE, "r");
    if (cfg) {
        fgets(folder, sizeof(folder), cfg);
        folder[strcspn(folder, "\r\n")] = 0;
        fclose(cfg);
        printf("[*] Folder loaded from %s:\n    %s\n", CONFIG_FILE, folder);
    } else {
        printf("Example: C:\\Users\\Milhas\\Desktop\\MNR Backup\\MNR Community Kart Packs\n");
        printf("[?] Enter the path to the mods/karts folder:\n> ");
        fgets(folder, sizeof(folder), stdin);
        folder[strcspn(folder, "\r\n")] = 0;

        cfg = fopen(CONFIG_FILE, "w");
        if (cfg) {
            fprintf(cfg, "%s\n", folder);
            fclose(cfg);
            printf("[+] Path saved in %s\n", CONFIG_FILE);
        } else {
            printf("[!] Could not create %s\n", CONFIG_FILE);
        }
    }

    printf("\n[*] Enter the text to search for:\n> ");
    fgets(searchFor, sizeof(searchFor), stdin);
    searchFor[strcspn(searchFor, "\r\n")] = 0;

    char output_dir[MAX_PATH_LEN];
    snprintf(output_dir, sizeof(output_dir), "%s\\Matched_Creations", folder);
    _mkdir(output_dir);

    printf("\n[*] Scanning folder: %s\n", folder);

    char search_path[MAX_PATH_LEN];
    snprintf(search_path, sizeof(search_path), "%s\\*.CMD", folder);

    struct _finddata_t file_info;
    intptr_t handle = _findfirst(search_path, &file_info);
    if (handle == -1) {
        printf("[!] No CMD files found.\n");
        return 1;
    }

    int total_files = 0;
    int found_count = 0;

    do {
        total_files++;
        char filepath[MAX_PATH_LEN];
        snprintf(filepath, sizeof(filepath), "%s\\%s", folder, file_info.name);

        FILE *f = fopen(filepath, "rb");
        if (!f) {
            printf("[!] Error opening %s\n", file_info.name);
            continue;
        }

        fseek(f, 0, SEEK_END);
        long len = ftell(f);
        rewind(f);

        char *buffer = malloc(len + 1);
        if (!buffer) {
            fclose(f);
            continue;
        }

        size_t bytes_read = fread(buffer, 1, len, f);
        buffer[bytes_read] = '\0';
        fclose(f);

        for (long i = 0; i < len; i++) {
            if (!isprint((unsigned char)buffer[i]) && !isspace((unsigned char)buffer[i])) {
                buffer[i] = ' ';
            }
        }

        char *lower_buffer = _strdup(buffer);
        char *lower_search = _strdup(searchFor);
        str_tolower(lower_buffer);
        str_tolower(lower_search);

        if (strstr(lower_buffer, lower_search)) {
            printf("\n[+] MATCH FOUND -> %s\n", file_info.name);
            found_count++;

            char base_name[MAX_PATH_LEN];
            strcpy(base_name, file_info.name);
            char *dot = strrchr(base_name, '.');
            if (dot) *dot = '\0';

            const char *related_exts[] = { ".CMD", ".PNG", ".SAV", "_SMALL.PNG" };
            for (int i = 0; i < 4; i++) {
                char rel_path[MAX_PATH_LEN];
                snprintf(rel_path, sizeof(rel_path), "%s\\%s%s", folder, base_name, related_exts[i]);
                if (_access(rel_path, 0) == 0) {
                    copy_file(rel_path, output_dir);
                } else {
                    printf("    [!] Missing: %s%s\n", base_name, related_exts[i]);
                }
            }
        } else {
            if (total_files % 100 == 0) {
                printf("\r[~] Files scanned: %d", total_files);
                fflush(stdout);
            }
        }

        free(buffer);
        free(lower_buffer);
        free(lower_search);

    } while (_findnext(handle, &file_info) == 0);

    _findclose(handle);

    printf("\n\n=== SCAN COMPLETE ===\n");
    printf("Total files scanned: %d\n", total_files);
    printf("Files containing '%s': %d\n", searchFor, found_count);
    printf("Output folder: %s\n", output_dir);
    printf("======================\n");

    printf("Press Enter to exit...");
    getchar();

    return 0;
}
