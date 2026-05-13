#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <fnmatch.h>
#include <stdlib.h>

void walk(const char* path, char filter_type, const char* name_pattern, int size_sign, off_t size_thresh);
void format_size(off_t size, char* buf);
void format_perms(mode_t mode, char* buf);

int main(const int argc, char** argv)
{
    if (argc == 2 && strcmp(argv[1], "--help") == 0)
    {
        printf("Usage: xfind <path> [--type f|d] [--name pattern] [--size +/-N[K|M|G]]\n");
        printf("  --type f          show files only\n");
        printf("  --type d          show directories only\n");
        printf("  --name \"*.c\"      filter by filename pattern\n");
        printf("  --size +1M        show files larger than 1MB\n");
        printf("  --size -500K      show files smaller than 500KB\n");
        return 0;
    }

    if (argc != 2 && argc != 4 && argc != 6 && argc != 8)
    {
        printf("Error: invalid arguments\n");
        printf("Usage: xfind <path> [--type f|d] [--name pattern] [--size +/-N[K|M|G]]\n");
        return 1;
    }

    char filter_type = 0;
    const char* name_pattern = NULL;

    int size_sign = 0; // +1 or -1, 0 means no filter
    off_t size_thresh = 0; // converted to bytes

    for (int i = 2; i < argc; i += 2)
    {
        if (strcmp(argv[i], "--type") == 0)
        {
            if (strcmp(argv[i + 1], "f") != 0 && strcmp(argv[i + 1], "d") != 0)
            {
                printf("Error: --type must be 'f' or 'd'\n");
                return 1;
            }
            filter_type = argv[i + 1][0];
        }
        else if (strcmp(argv[i], "--name") == 0)
        {
            name_pattern = argv[i + 1];
        }
        else if (strcmp(argv[i], "--size") == 0)
        {
            const char sign_char = argv[i + 1][0];
            size_sign = (sign_char == '+') ? 1 : -1;

            const long value = atol(argv[i + 1] + 1);

            const char unit = argv[i + 1][strlen(argv[i + 1]) - 1];
            if (unit == 'K') size_thresh = value * 1024;
            else if (unit == 'M') size_thresh = value * 1048576;
            else if (unit == 'G') size_thresh = value * 1073741824;
            else size_thresh = value;
        }
        else
        {
            printf("Error: unknown flag '%s'\n", argv[i]);
            return 1;
        }
    }

    walk(argv[1], filter_type, name_pattern, size_sign, size_thresh);

    return 0;
}

void walk(
    const char* path,
    const char filter_type,
    const char* name_pattern,
    const int size_sign,
    const off_t size_thresh
)
{
    DIR* dir = opendir(path);

    if (dir == NULL)
    {
        perror(path);
        return;
    }

    struct dirent* entry;
    char full_path[1024];

    while ((entry = readdir(dir)) != NULL)
    {
        char size_buf[32];
        char perms_buf[11];

        if (strcmp(entry->d_name, "..") == 0 || strcmp(entry->d_name, ".") == 0)
            continue;

        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);

        struct stat sb;
        stat(full_path, &sb);

        if (S_ISREG(sb.st_mode) && filter_type != 'd')
        {
            if (size_sign == +1 && sb.st_size <= size_thresh) continue;
            if (size_sign == -1 && sb.st_size >= size_thresh) continue;

            format_size(sb.st_size, size_buf);
            format_perms(sb.st_mode, perms_buf);

            if (name_pattern == NULL || fnmatch(name_pattern, entry->d_name, 0) == 0)
            {
                printf("%-130s\t", full_path);
                printf("%10s\t", size_buf);
                printf("%s\n", perms_buf);
            }
        }
        if (S_ISDIR(sb.st_mode))
        {
            if (filter_type == 'd')
            {
                printf("%s\n", full_path);
            }
            walk(full_path, filter_type, name_pattern, size_sign, size_thresh);
        }
    }

    closedir(dir);
}

void format_size(const off_t size, char* buf)
{
    if (size < 1024)
        snprintf(buf, 32, "%lldB", (long long)size);
    else if (size < 1048576)
        snprintf(buf, 32, "%.1fKB", size / 1024.0);
    else
        snprintf(buf, 32, "%.1fMB", size / 1048576.0);
}

void format_perms(const mode_t mode, char* buf)
{
    buf[0] = S_ISDIR(mode) ? 'd' : '-';
    buf[1] = (mode & S_IRUSR) ? 'r' : '-';
    buf[2] = (mode & S_IWUSR) ? 'w' : '-';
    buf[3] = (mode & S_IXUSR) ? 'x' : '-';
    buf[4] = (mode & S_IRGRP) ? 'r' : '-';
    buf[5] = (mode & S_IWGRP) ? 'w' : '-';
    buf[6] = (mode & S_IXGRP) ? 'x' : '-';
    buf[7] = (mode & S_IROTH) ? 'r' : '-';
    buf[8] = (mode & S_IWOTH) ? 'w' : '-';
    buf[9] = (mode & S_IXOTH) ? 'x' : '-';
    buf[10] = '\0';
}
