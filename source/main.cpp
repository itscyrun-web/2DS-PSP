#include <3ds.h>
#include <dirent.h>
#include <cstdio>
#include <cstring>

static const char* PSP_FOLDER = "sdmc:/roms/psp";
static const char* HOMEBREW_FOLDER = "sdmc:/PSP/GAME";
static const int MAX_GAMES = 64;
static const int NAME_SIZE = 256;

static char games[MAX_GAMES][NAME_SIZE];
static char gamePaths[MAX_GAMES][NAME_SIZE];
static int gameCount = 0;
static int selected = 0;
static bool pspFolderAvailable = false;
static bool homebrewFolderAvailable = false;
static char statusMessage[NAME_SIZE] = "Put PSP files in /roms/psp or homebrew in /PSP/GAME";
static char pbpInfo[768] = "Press A on a PBP file to inspect its header.";

static u32 readLe32(const unsigned char* bytes)
{
    return (u32)bytes[0] |
           ((u32)bytes[1] << 8) |
           ((u32)bytes[2] << 16) |
           ((u32)bytes[3] << 24);
}

static u16 readLe16(const unsigned char* bytes)
{
    return (u16)bytes[0] | ((u16)bytes[1] << 8);
}

static bool inspectPspElf(FILE* file, u32 start, u32 end, char* info, size_t infoSize)
{
    if (!file || !info || end <= start || end - start < 52) {
        snprintf(info, infoSize, "DATA.PSP section is too small for an ELF header.");
        return false;
    }

    unsigned char elf[52];
    if (fseek(file, (long)start, SEEK_SET) != 0 ||
        fread(elf, 1, sizeof(elf), file) != sizeof(elf)) {
        snprintf(info, infoSize, "Could not read DATA.PSP ELF header.");
        return false;
    }

    if (elf[0] != 0x7F || elf[1] != 'E' || elf[2] != 'L' || elf[3] != 'F') {
        snprintf(info, infoSize, "DATA.PSP is not an ELF executable.");
        return false;
    }

    if (elf[4] != 1 || elf[5] != 1) {
        snprintf(info, infoSize, "ELF found, but it is not 32-bit little-endian.");
        return false;
    }

    u16 elfType = readLe16(&elf[16]);
    u16 machine = readLe16(&elf[18]);
    u32 elfVersion = readLe32(&elf[20]);
    if (machine != 8) {
        snprintf(info, infoSize, "ELF found, but its machine type is not MIPS.");
        return false;
    }
    if (elfVersion != 1) {
        snprintf(info, infoSize, "MIPS ELF found, but its ELF version is unsupported.");
        return false;
    }

    u32 entry = readLe32(&elf[24]);
    u32 programOffset = readLe32(&elf[28]);
    u32 sectionOffset = readLe32(&elf[32]);
    u16 elfHeaderSize = readLe16(&elf[40]);
    u16 programEntrySize = readLe16(&elf[42]);
    u16 programCount = readLe16(&elf[44]);
    u16 sectionEntrySize = readLe16(&elf[46]);
    u16 sectionCount = readLe16(&elf[48]);

    if (elfHeaderSize < 52 ||
        (elfType != 2 && elfType != 3) ||
        (programCount > 0 && programEntrySize < 32) ||
        programOffset > end - start ||
        (programCount > 0 && (u32)programCount >
         (end - start - programOffset) / programEntrySize) ||
        (sectionCount > 0 && (sectionEntrySize < 40 || sectionOffset > end - start ||
         (u32)sectionCount > (end - start - sectionOffset) / sectionEntrySize))) {
        snprintf(info, infoSize, "ELF header found, but program-header bounds are invalid.");
        return false;
    }

    unsigned int loadableSegments = 0;
    unsigned long totalMemoryBytes = 0;
    bool entryPointMapped = false;
    bool segmentsValid = true;
    unsigned int executableSegments = 0;
    unsigned int executableSections = 0;
    bool sectionsValid = true;

    // ELF section header zero is reserved. Its name, type, flags, address,
    // file offset, alignment, and entry size must be zero. Size/link/info may
    // carry extended numbering values, so they are intentionally not checked.
    if (sectionCount > 0) {
        unsigned char nullSection[40];
        if (fseek(file, (long)start + (long)sectionOffset, SEEK_SET) != 0 ||
            fread(nullSection, 1, sizeof(nullSection), file) != sizeof(nullSection) ||
            readLe32(&nullSection[0]) != 0 ||
            readLe32(&nullSection[4]) != 0 ||
            readLe32(&nullSection[8]) != 0 ||
            readLe32(&nullSection[12]) != 0 ||
            readLe32(&nullSection[16]) != 0 ||
            readLe32(&nullSection[32]) != 0 ||
            readLe32(&nullSection[36]) != 0) {
            sectionsValid = false;
        }
    }

    // Validate the section-name string-table reference when one is present.
    u16 sectionNameIndex = readLe16(&elf[50]);
    if (sectionCount > 0 && sectionNameIndex != 0) {
        if (sectionNameIndex >= sectionCount) {
            sectionsValid = false;
        } else {
            unsigned char nameSection[40];
            long namePosition = (long)start + (long)sectionOffset +
                                (long)(sectionNameIndex * sectionEntrySize);
            if (fseek(file, namePosition, SEEK_SET) != 0 ||
                fread(nameSection, 1, sizeof(nameSection), file) != sizeof(nameSection) ||
                readLe32(&nameSection[4]) != 3) { // SHT_STRTAB
                sectionsValid = false;
            } else {
                u32 nameOffset = readLe32(&nameSection[16]);
                u32 nameBytes = readLe32(&nameSection[20]);
                if (nameOffset > end - start || nameBytes > end - start - nameOffset)
                    sectionsValid = false;
            }
        }
    }

    for (u32 i = 0; i < programCount; ++i) {
        unsigned char ph[32];
        long phPosition = (long)start + (long)programOffset +
                          (long)(i * programEntrySize);
        if (fseek(file, phPosition, SEEK_SET) != 0 ||
            fread(ph, 1, sizeof(ph), file) != sizeof(ph)) {
            snprintf(info, infoSize, "ELF found, but a program header could not be read.");
            return false;
        }

        u32 segmentType = readLe32(&ph[0]);
        u32 fileOffset = readLe32(&ph[4]);
        u32 virtualAddress = readLe32(&ph[8]);
        u32 fileBytes = readLe32(&ph[16]);
        u32 memoryBytes = readLe32(&ph[20]);
        u32 flags = readLe32(&ph[24]);
        u32 alignment = readLe32(&ph[28]);
        if (segmentType == 1) { // PT_LOAD
            bool alignmentValid = alignment <= 1 ||
                (((alignment & (alignment - 1)) == 0) &&
                 (fileOffset % alignment) == (virtualAddress % alignment));
            if (fileOffset > end - start || fileBytes > end - start - fileOffset ||
                memoryBytes < fileBytes ||
                !alignmentValid ||
                (unsigned long long)virtualAddress + memoryBytes > 0x100000000ULL) {
                segmentsValid = false;
                continue;
            }
            ++loadableSegments;
            totalMemoryBytes += memoryBytes;
            if (flags & 1) ++executableSegments; // PF_X
            // The entry point must refer to bytes stored in the ELF,
            // not merely zero-filled memory reserved by the segment.
            if ((unsigned long long)entry >= virtualAddress &&
                (unsigned long long)entry < (unsigned long long)virtualAddress + fileBytes &&
                (flags & 1))
                entryPointMapped = true;
        }
    }

    for (u32 i = 0; i < sectionCount; ++i) {
        unsigned char sh[40];
        long shPosition = (long)start + (long)sectionOffset +
                          (long)(i * sectionEntrySize);
        if (fseek(file, shPosition, SEEK_SET) != 0 ||
            fread(sh, 1, sizeof(sh), file) != sizeof(sh)) {
            sectionsValid = false;
            break;
        }

        u32 sectionType = readLe32(&sh[4]);
        u32 sectionFlags = readLe32(&sh[8]);
        u32 sectionAddress = readLe32(&sh[12]);
        u32 sectionFileOffset = readLe32(&sh[16]);
        u32 sectionBytes = readLe32(&sh[20]);
        u32 sectionAlignment = readLe32(&sh[32]);
        bool alignmentValid = sectionAlignment <= 1 ||
            (((sectionAlignment & (sectionAlignment - 1)) == 0) &&
             (sectionFileOffset % sectionAlignment) ==
             (sectionAddress % sectionAlignment));
        bool addressRangeValid = !(sectionFlags & 2) ||
            (unsigned long long)sectionAddress + sectionBytes <= 0x100000000ULL;
        // Sections that are not allocated into memory must not claim a
        // runtime address. SHF_ALLOC sections are checked for 32-bit wrap.
        bool nonAllocatedAddressValid = (sectionFlags & 2) || sectionAddress == 0;
        if (!alignmentValid || !addressRangeValid || !nonAllocatedAddressValid ||
            (sectionType != 8 &&
             (sectionFileOffset > end - start ||
              sectionBytes > end - start - sectionFileOffset))) {
            sectionsValid = false;
            break;
        }
        if ((sectionFlags & 4) && sectionType != 8)
            ++executableSections;
    }

    if ((entry & 3) != 0) {
        entryPointMapped = false;
    }

    // Check every section name offset against the selected string table.
    if (sectionCount > 0 && sectionNameIndex != 0 && sectionsValid) {
        unsigned char nameSection[40];
        long namePosition = (long)start + (long)sectionOffset +
                            (long)(sectionNameIndex * sectionEntrySize);
        if (fseek(file, namePosition, SEEK_SET) != 0 ||
            fread(nameSection, 1, sizeof(nameSection), file) != sizeof(nameSection)) {
            sectionsValid = false;
        } else {
            u32 namesOffset = readLe32(&nameSection[16]);
            u32 namesBytes = readLe32(&nameSection[20]);
            // A valid ELF section-name table starts with the empty name
            // and contains a terminating NUL at the end of its data.
            if (namesBytes == 0) {
                sectionsValid = false;
            } else {
                unsigned char firstNameByte = 1;
                unsigned char lastNameByte = 1;
                if (fseek(file, (long)start + namesOffset, SEEK_SET) != 0 ||
                    fread(&firstNameByte, 1, 1, file) != 1 ||
                    fseek(file, (long)start + namesOffset + namesBytes - 1, SEEK_SET) != 0 ||
                    fread(&lastNameByte, 1, 1, file) != 1 ||
                    firstNameByte != 0 || lastNameByte != 0) {
                    sectionsValid = false;
                }
            }
            for (u32 i = 0; i < sectionCount && sectionsValid; ++i) {
                unsigned char sh[40];
                long shPosition = (long)start + (long)sectionOffset +
                                  (long)(i * sectionEntrySize);
                if (fseek(file, shPosition, SEEK_SET) != 0 ||
                    fread(sh, 1, sizeof(sh), file) != sizeof(sh)) {
                    sectionsValid = false;
                    break;
                }
                u32 nameOffset = readLe32(&sh[0]);
                if (nameOffset >= namesBytes && nameOffset != 0) {
                    sectionsValid = false;
                    break;
                }
                if (nameOffset != 0) {
                    // A section name must begin immediately after a NUL
                    // separator, not in the middle of another name.
                    unsigned char previousByte = 1;
                    if (fseek(file, (long)start + namesOffset + nameOffset - 1, SEEK_SET) != 0 ||
                        fread(&previousByte, 1, 1, file) != 1 || previousByte != 0) {
                        sectionsValid = false;
                        break;
                    }
                    bool terminated = false;
                    if (fseek(file, (long)start + namesOffset + nameOffset, SEEK_SET) != 0) {
                        sectionsValid = false;
                        break;
                    }
                    for (u32 j = nameOffset; j < namesBytes; ++j) {
                        int ch = fgetc(file);
                        if (ch == EOF) break;
                        if (ch == 0) {
                            terminated = true;
                            break;
                        }
                    }
                    if (!terminated) sectionsValid = false;
                }
            }
        }
    }

    snprintf(info, infoSize,
             "%s ELF (%s); entry 0x%08lX (%s); %u program / %u section headers; %u loadable / %u executable segments; %u executable sections; %lu memory bytes; %s / %s.",
             machine == 8 ? "MIPS" : "Unknown-machine",
             elfType == 2 ? "EXEC" : "DYN",
             (unsigned long)entry, entryPointMapped ? "executable" : "not executable",
             (unsigned int)programCount, (unsigned int)sectionCount,
             loadableSegments, executableSegments, executableSections,
             totalMemoryBytes, segmentsValid ? "segment bounds valid" : "invalid segment bounds found",
             sectionsValid ? "section bounds valid" : "invalid section bounds found");
    return machine == 8 && segmentsValid && sectionsValid &&
           loadableSegments > 0 && entryPointMapped;
}

static bool readPbpTitle(FILE* file, u32 start, u32 end, char* title, size_t titleSize)
{
    if (!file || !title || titleSize == 0 || end <= start || end - start < 20)
        return false;

    unsigned char h[20];
    if (fseek(file, (long)start, SEEK_SET) != 0 ||
        fread(h, 1, sizeof(h), file) != sizeof(h))
        return false;
    if (h[0] != 0 || h[1] != 'P' || h[2] != 'S' || h[3] != 'F')
        return false;

    u32 keyTable = readLe32(&h[8]);
    u32 dataTable = readLe32(&h[12]);
    u32 count = readLe32(&h[16]);
    u32 size = end - start;
    if (count > 128 || keyTable >= size || dataTable >= size ||
        20 + count * 16 > size)
        return false;

    for (u32 i = 0; i < count; ++i) {
        unsigned char e[16];
        if (fseek(file, (long)start + 20 + (long)(i * 16), SEEK_SET) != 0 ||
            fread(e, 1, sizeof(e), file) != sizeof(e))
            return false;

        u32 keyPos = keyTable + readLe16(&e[0]);
        u32 length = readLe32(&e[4]);
        u32 dataPos = readLe32(&e[12]);
        if (keyPos >= size || dataPos > size - dataTable ||
            length > size - dataTable - dataPos)
            continue;

        char key[32] = {};
        if (fseek(file, (long)start + keyPos, SEEK_SET) != 0)
            continue;
        if (fread(key, 1, sizeof(key) - 1, file) == 0)
            continue;
        if (strcmp(key, "TITLE") != 0 || length == 0)
            continue;

        size_t n = length < titleSize - 1 ? length : titleSize - 1;
        if (fseek(file, (long)start + dataTable + dataPos, SEEK_SET) != 0 ||
            fread(title, 1, n, file) != n)
            return false;
        title[n] = '\\0';
        return title[0] != '\\0';
    }
    return false;
}

static void inspectPbp(const char* path)
{
    FILE* file = fopen(path, "rb");
    if (!file) {
        snprintf(pbpInfo, sizeof(pbpInfo), "Could not open selected file.");
        return;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        snprintf(pbpInfo, sizeof(pbpInfo), "Could not read file size.");
        return;
    }

    long fileSize = ftell(file);
    if (fileSize < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        snprintf(pbpInfo, sizeof(pbpInfo), "Could not determine file size.");
        return;
    }

    unsigned char header[40];
    size_t bytesRead = fread(header, 1, sizeof(header), file);
    if (bytesRead != sizeof(header)) {
        fclose(file);
        snprintf(pbpInfo, sizeof(pbpInfo), "File is too small for a PBP header.");
        return;
    }

    if (header[0] != 0x00 || header[1] != 'P' ||
        header[2] != 'B' || header[3] != 'P') {
        fclose(file);
        snprintf(pbpInfo, sizeof(pbpInfo), "Not a valid PBP file (magic mismatch).");
        return;
    }

    u32 version = readLe32(&header[4]);
    u32 offsets[8];
    bool offsetsValid = true;
    for (int i = 0; i < 8; ++i) {
        offsets[i] = readLe32(&header[8 + (i * 4)]);
        if (offsets[i] < sizeof(header) ||
            offsets[i] > (u32)fileSize ||
            (i > 0 && offsets[i] < offsets[i - 1])) {
            offsetsValid = false;
        }
    }

    char title[128] = {};
    bool titleFound = offsetsValid && offsets[1] > offsets[0] &&
        readPbpTitle(file, offsets[0], offsets[1], title, sizeof(title));
    char elfInfo[160] = "DATA.PSP section bounds are invalid.";
    if (offsetsValid && offsets[7] > offsets[6])
        inspectPspElf(file, offsets[6], offsets[7], elfInfo, sizeof(elfInfo));
    fclose(file);

    snprintf(pbpInfo, sizeof(pbpInfo),
             "PBP HEADER: VALID\\nTitle: %.100s\\nSize: %ld bytes\\nVersion: 0x%08lX\\n"
             "PARAM %lu  ICON0 %lu  ICON1 %lu  PIC0 %lu\\n"
             "PIC1 %lu  SND0 %lu  DATA.PSP %lu  DATA.PSAR %lu\\n"
             "Offsets: %s\\nPSP ELF: %.145s",
             titleFound ? title : "Not found",
             fileSize, (unsigned long)version,
             (unsigned long)offsets[0], (unsigned long)offsets[1],
             (unsigned long)offsets[2], (unsigned long)offsets[3],
             (unsigned long)offsets[4], (unsigned long)offsets[5],
             (unsigned long)offsets[6], (unsigned long)offsets[7],
             offsetsValid ? "valid-looking" : "invalid / unordered",
             elfInfo);
}

static bool hasExtension(const char* path, const char* wanted)
{
    const char* dot = strrchr(path, '.');
    if (!dot) return false;

    while (*dot && *wanted) {
        char a = *dot++;
        char b = *wanted++;
        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
        if (a != b) return false;
    }
    return *dot == '\\0' && *wanted == '\\0';
}

static bool isPspFile(const char* name)
{
    return hasExtension(name, ".iso") ||
           hasExtension(name, ".cso") ||
           hasExtension(name, ".pbp");
}

static bool addGame(const char* displayName, const char* path)
{
    if (gameCount >= MAX_GAMES) return false;

    strncpy(games[gameCount], displayName, NAME_SIZE - 1);
    games[gameCount][NAME_SIZE - 1] = '\0';
    strncpy(gamePaths[gameCount], path, NAME_SIZE - 1);
    gamePaths[gameCount][NAME_SIZE - 1] = '\0';
    ++gameCount;
    return true;
}

static void scanLoosePspFiles()
{
    DIR* dir = opendir(PSP_FOLDER);
    if (!dir) return;

    pspFolderAvailable = true;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL && gameCount < MAX_GAMES) {
        if (entry->d_name[0] == '.' || !isPspFile(entry->d_name))
            continue;

        char fullPath[NAME_SIZE];
        snprintf(fullPath, sizeof(fullPath), "%s/%s", PSP_FOLDER, entry->d_name);
        addGame(entry->d_name, fullPath);
    }

    closedir(dir);
}

static bool getPbpTitleFromPath(const char* path, char* title, size_t titleSize)
{
    FILE* file = fopen(path, "rb");
    if (!file) return false;

    unsigned char header[40];
    if (fread(header, 1, sizeof(header), file) != sizeof(header) ||
        header[0] != 0 || header[1] != 'P' ||
        header[2] != 'B' || header[3] != 'P') {
        fclose(file);
        return false;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return false;
    }
    long fileSize = ftell(file);
    u32 start = readLe32(&header[8]);
    u32 end = readLe32(&header[12]);
    bool valid = fileSize >= 0 && start >= 40 && end > start &&
                 end <= (u32)fileSize;
    bool found = valid && readPbpTitle(file, start, end, title, titleSize);
    fclose(file);
    return found;
}

static void scanPspHomebrew()
{
    DIR* dir = opendir(HOMEBREW_FOLDER);
    if (!dir) return;

    homebrewFolderAvailable = true;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL && gameCount < MAX_GAMES) {
        if (entry->d_name[0] == '.') continue;

        char gameDirectory[NAME_SIZE];
        char ebootPath[NAME_SIZE];
        snprintf(gameDirectory, sizeof(gameDirectory), "%s/%s", HOMEBREW_FOLDER, entry->d_name);

        DIR* gameDir = opendir(gameDirectory);
        if (!gameDir) continue;
        closedir(gameDir);

        snprintf(ebootPath, sizeof(ebootPath), "%s/EBOOT.PBP", gameDirectory);
        FILE* eboot = fopen(ebootPath, "rb");
        if (!eboot) continue;
        fclose(eboot);

        char displayName[NAME_SIZE];
        char actualTitle[128] = {};
        if (getPbpTitleFromPath(ebootPath, actualTitle, sizeof(actualTitle)))
            snprintf(displayName, sizeof(displayName), "%.220s [Homebrew]", actualTitle);
        else
            snprintf(displayName, sizeof(displayName), "%.220s [Homebrew]", entry->d_name);
        addGame(displayName, ebootPath);
    }

    closedir(dir);
}

static void scanPspFolders()
{
    gameCount = 0;
    selected = 0;
    pspFolderAvailable = false;
    homebrewFolderAvailable = false;
    snprintf(pbpInfo, sizeof(pbpInfo), "Press A on a PBP file to inspect its header.");

    scanLoosePspFiles();
    scanPspHomebrew();

    if (gameCount == 0) {
        snprintf(statusMessage, sizeof(statusMessage),
                 "No games found. Check /roms/psp and /PSP/GAME.");
    } else {
        snprintf(statusMessage, sizeof(statusMessage),
                 "Found %d PSP file(s) or homebrew app(s).", gameCount);
    }
}

int main()
{
    gfxInitDefault();

    PrintConsole topScreen;
    PrintConsole bottomScreen;
    consoleInit(GFX_TOP, &topScreen);
    consoleInit(GFX_BOTTOM, &bottomScreen);

    scanPspFolders();

    while (aptMainLoop()) {
        consoleSelect(&topScreen);
        consoleClear();
        printf("2DS-PSP  |  GAME BROWSER\n");
        printf("--------------------------------\n");
        printf("Scanning two SD card locations:\n");
        printf(" /roms/psp (ISO / CSO / PBP)\n");
        printf(" /PSP/GAME/*/EBOOT.PBP\n\n");

        if (gameCount == 0) {
            printf("No supported games found.\n\n");
            printf("Add files to either folder above,\n");
            printf("then press Y to scan again.\n");
        } else {
            int first = (selected / 8) * 8;
            for (int i = first; i < gameCount && i < first + 8; ++i)
                printf("%s %s\n", i == selected ? ">" : " ", games[i]);
            printf("\nItem %d of %d\n", selected + 1, gameCount);
        }

        printf("\n%s\n", statusMessage);

        consoleSelect(&bottomScreen);
        consoleClear();
        printf("CONTROLS\n\n");
        printf("UP / DOWN  - Choose game\n");
        printf("A          - Inspect PBP header\n");
        printf("Y          - Rescan SD card\n");
        printf("START      - Exit\n\n");
        printf("SELECTED PATH\n");
        if (gameCount > 0)
            printf("%.230s\n", gamePaths[selected]);
        else
            printf("(none)\n");

        printf("\nPBP INSPECTOR\n");
        printf("%s\n", pbpInfo);
        printf("\nNote: inspection only; no game loading.\n");

        hidScanInput();
        const u32 keysDown = hidKeysDown;

        if ((keysDown & KEY_DOWN) && gameCount > 0 && selected < gameCount - 1)
            ++selected;
        if ((keysDown & KEY_UP) && gameCount > 0 && selected > 0)
            --selected;
        if (keysDown & KEY_Y)
            scanPspFolders();
        if ((keysDown & KEY_A) && gameCount > 0) {
            const char* path = gamePaths[selected];
            const char* dot = strrchr(path, '.');
            if (dot && hasExtension(path, ".pbp"))
                inspectPbp(path);
            else
                snprintf(pbpInfo, sizeof(pbpInfo),
                         "Selected file is not a .PBP file.\nISO/CSO inspection is not implemented.");
            snprintf(statusMessage, sizeof(statusMessage),
                     "Inspected: %.220s", games[selected]);
        }
        if (keysDown & KEY_START)
            break;

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}
