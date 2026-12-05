// well hello there

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <fat.h>
#include <ogc/lwp_watchdog.h>
#include "grabmii.h"

int main(int argc, char **argv) {
    init_video();
    WPAD_Init();
    PAD_Init();
    bool useUSB = false;
    bool deviceReady = false;
    bool lastUSB = !useUSB;
    u64 lastCheck = 0;
    int konamiPos = 0;
    u64 konamiDeadline = 0;
    const u32 konami[11] = { PAD_BUTTON_UP, PAD_BUTTON_UP, PAD_BUTTON_DOWN, PAD_BUTTON_DOWN, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT, PAD_BUTTON_B, PAD_BUTTON_A, PAD_BUTTON_START };
    fatInitDefault(); 
    ISFS_Initialize();

    while (1) {
        u32 pressed = readButtons();
        u32 gcPressed = readGcButtons();
        u64 now = (u64)ticks_to_millisecs(gettime());
        if (konamiPos >= 8 && now >= konamiDeadline) konamiPos = 0;
        if (gcPressed) {
            if (gcPressed & konami[konamiPos]) {
                konamiPos++;
                if (konamiPos >= 8) konamiDeadline = now + 3000;
                if (konamiPos == 11) {
                    konamiPos = 0;
                    printf(CLS);
                    printf("You're blue now. That's my attack! Nyeh heh heh!\n");
                    sleep(3);
                    readButtons();
                    textColor = BLUE_TEXT;
                    printf("%s", textColor);
                    printf(CLS);
                    continue;
                }
            } else if (gcPressed & PAD_BUTTON_UP) {
                konamiPos = (konamiPos == 2) ? 2 : 1;
            } else {
                konamiPos = 0;
            }
        }
        if (konamiPos >= 8) pressed &= ~(WPAD_BUTTON_B | WPAD_BUTTON_A | WPAD_BUTTON_PLUS);
        if (pressed & WPAD_BUTTON_MINUS) {
            useUSB = !useUSB;
            printf(CLS);
        }

        char *device = useUSB ? "usb:/" : "sd:/";
        char backupDir[64];
        sprintf(backupDir, "%smii_backup", device);
        if (useUSB != lastUSB || now - lastCheck >= 1000 || (pressed & (WPAD_BUTTON_A | WPAD_BUTTON_B | WPAD_BUTTON_1 | WPAD_BUTTON_2))) {
            deviceReady = isDeviceReady(device);
            lastUSB = useUSB;
            lastCheck = now;
        }

        printf("\x1b[2;0H");
        printf("==========================================\n");
        printf("         GrabMii v%s by Null          \n", GRABMII_VERSION);
        printf("==========================================\n\n");
        printf("Target Device: [ %s ] (Press - to swap)\n", device);
        if (deviceReady) {
            printf("Status: \x1b[38;5;46mInitialized%s\n", textColor); // Green for good
        } else {
            printf("Status: \x1b[38;5;196mNot Initialized%s\n", textColor); // Red for bad (not really, just wasn't initialized)
        }
        printf("------------------------------------------\n");
        printf("A: Select a Mii from NAND to Backup to %s\n", device);
        printf("B: Select a Mii from %s to Import to NAND\n", device);
        printf("1: Select a Mii from %s to Convert\n", device);
        printf("2: Dump/Import a RFL_DB.dat (Mii Database) backup\n");
        printf("Home: Exit App\n");

        if (pressed & WPAD_BUTTON_HOME) {
            printf("Bye bye!\n");
            VIDEO_WaitVSync();
            sleep(1);
            ISFS_Deinitialize();
            VIDEO_SetBlack(true);
            VIDEO_Flush();
            VIDEO_WaitVSync();            
            exit(0);
        }

        // 1 BUTTON LOGIC 
        if (pressed & WPAD_BUTTON_1) {
            if (deviceReady) {
                if (showMiiExplanation()) { 
                    runConvertMenu(backupDir, device);
                } else {
                    printf("\nCancelled.\n");
                    sleep(1);
                }
                printf(CLS);
            } else {
                printf("\nCannot access %s. Make sure it is plugged in.\n", device);
                sleep(2);
                printf(CLS);
            }
        }

        // 2 BUTTON LOGIC 
        if (pressed & WPAD_BUTTON_2) {
            if (deviceReady) {
                runDbMenu(backupDir, device);
                printf(CLS);
            } else {
                printf("\nCannot access %s. Make sure it is plugged in.\n", device);
                sleep(2);
                printf(CLS);
            }
        }

        // B BUTTON LOGIC 
        if (pressed & WPAD_BUTTON_B) {
            if (deviceReady) {
                if (showNandWarning() && askBackupRflDb()) { 
                    MiiItem items[MAX_MIIS];
                    int count = loadFilesystemMiis(backupDir, items);
                    runChecklistMenu(items, count, true, backupDir, device);
                } else {
                    printf("\nCancelled.\n");
                    sleep(1);
                }
                printf(CLS);
            } else {
                printf("\nCannot access %s. Make sure it is plugged in.\n", device);
                sleep(2);
                printf(CLS);
            }
        }

        // A BUTTON LOGIC 
        if (pressed & WPAD_BUTTON_A) {
            if (deviceReady) {
                MiiItem items[MAX_MIIS];
                int count = loadNandMiis(items, NULL);
                if (count < 0) {
                    showNandReadError(count);
                } else {
                    runChecklistMenu(items, count, false, backupDir, device);
                }
                printf(CLS);
            } else {
                printf("\nCannot access %s. Make sure it is plugged in.\n", device);
                sleep(2);
                printf(CLS);
            }
        }
        VIDEO_WaitVSync();
    }
    return 0;
}
