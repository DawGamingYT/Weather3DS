#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <malloc.h>
#include <math.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#define SOC_ALIGN      0x1000
#define SOC_BUFFERSIZE 0x100000

static u32 *SOC_buffer = NULL;

char city[40]       = "Marseille";
char statusMsg[64]  = "Ready";
char condText[64]   = "Loading...";
char tempText[32]   = "-- C";
char windText[32]   = "Wind: --";
char humText[32]    = "Humidity: --";
int  weatherType    = 0; // 0=Soleil, 1=Nuages, 2=Pluie, 3=Neige

void parseWeather(const char* raw) {
    // Format attendu depuis wttr.in: Condition|Temp|Wind|Humidity (ex: Sunny|+18°C|15km/h|55%)
    char buf[256];
    strncpy(buf, raw, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    // Nettoyer le symbole ° (UTF-8 0xC2 0xB0) pour l'affichage citro2d
    char clean[256];
    int j = 0;
    for (int i = 0; buf[i] != '\0' && j < 250; i++) {
        if ((unsigned char)buf[i] == 0xC2 || (unsigned char)buf[i] == 0xB0) continue;
        if (buf[i] == '\r' || buf[i] == '\n') break;
        clean[j++] = buf[i];
    }
    clean[j] = '\0';

    char* p1 = strtok(clean, "|");
    char* p2 = strtok(NULL, "|");
    char* p3 = strtok(NULL, "|");
    char* p4 = strtok(NULL, "|");

    if (p1) strncpy(condText, p1, sizeof(condText) - 1);
    if (p2) strncpy(tempText, p2, sizeof(tempText) - 1);
    if (p3) snprintf(windText, sizeof(windText), "Wind: %s", p3);
    if (p4) snprintf(humText, sizeof(humText), "Humidity: %s", p4);

    // Détection de l'animation météo
    if (strstr(condText, "Rain") || strstr(condText, "Drizzle") || strstr(condText, "Shower") || strstr(condText, "Thunder")) {
        weatherType = 2;
    } else if (strstr(condText, "Snow") || strstr(condText, "Ice") || strstr(condText, "Sleet")) {
        weatherType = 3;
    } else if (strstr(condText, "Cloud") || strstr(condText, "Overcast") || strstr(condText, "Mist") || strstr(condText, "Fog")) {
        weatherType = 1;
    } else {
        weatherType = 0;
    }
}
void fetchWeather(const char* targetCity) {
    snprintf(statusMsg, sizeof(statusMsg), "Updating %s...", targetCity);

    struct hostent* he = gethostbyname("wttr.in");
    if (!he) {
        snprintf(statusMsg, sizeof(statusMsg), "Error: No Wi-Fi / DNS");
        return;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        snprintf(statusMsg, sizeof(statusMsg), "Error: Socket failed");
        return;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(80);
    memcpy(&addr.sin_addr, he->h_addr_list[0], he->h_length);

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        snprintf(statusMsg, sizeof(statusMsg), "Error: Server unreachable");
        close(sock);
        return;
    }

    // Encoder les espaces en %20
    char encCity[96];
    int k = 0;
    for (int i = 0; targetCity[i] != '\0' && k < 90; i++) {
        if (targetCity[i] == ' ') { encCity[k++] = '%'; encCity[k++] = '2'; encCity[k++] = '0'; }
        else encCity[k++] = targetCity[i];
    }
    encCity[k] = '\0';

    char req[320];
    snprintf(req, sizeof(req),
        "GET /%s?format=%%C|%%t|%%w|%%h HTTP/1.1\r\n"
        "Host: wttr.in\r\n"
        "User-Agent: curl/7.68.0\r\n"
        "Connection: close\r\n\r\n", encCity);

    send(sock, req, strlen(req), 0);

    char resp[2048];
    int total = 0, n = 0;
    while ((n = recv(sock, resp + total, sizeof(resp) - 1 - total, 0)) > 0) {
        total += n;
        if (total >= (int)sizeof(resp) - 1) break;
    }
    resp[total] = '\0';
    close(sock);

    char* body = strstr(resp, "\r\n\r\n");
    if (body && strlen(body + 4) > 3) {
        parseWeather(body + 4);
        snprintf(statusMsg, sizeof(statusMsg), "Updated: %s", targetCity);
    } else {
        snprintf(statusMsg, sizeof(statusMsg), "City not found!");
    }
}

void drawSun(float cx, float cy, int fr) {
    float pulse = sinf(fr * 0.08f) * 3.0f;
    C2D_DrawRectSolid(cx - 24 - pulse/2, cy - 24 - pulse/2, 0, 48 + pulse, 48 + pulse, C2D_Color32(255, 190, 30, 120));
    C2D_DrawRectSolid(cx - 18, cy - 18, 0, 36, 36, C2D_Color32(255, 225, 50, 255));
    C2D_DrawRectSolid(cx - 14, cy - 14, 0, 28, 28, C2D_Color32(255, 245, 120, 255));
}

void drawCloud(float x, float y) {
    u32 cShadow = C2D_Color32(190, 200, 215, 255);
    u32 cWhite  = C2D_Color32(245, 248, 255, 255);
    C2D_DrawRectSolid(x, y + 10, 0, 64, 18, cShadow);
    C2D_DrawRectSolid(x + 2, y + 8, 0, 60, 16, cWhite);
    C2D_DrawRectSolid(x + 12, y, 0, 24, 14, cWhite);
    C2D_DrawRectSolid(x + 30, y + 3, 0, 20, 12, cWhite);
}

void drawWeatherScene(int type, int fr) {
    if (type == 0) {
        drawSun(315.0f, 75.0f, fr);
        float cx = fmodf(fr * 0.25f, 460.0f) - 60.0f;
        drawCloud(cx, 155.0f);
    } else if (type == 1) {
        float c1 = fmodf(fr * 0.35f, 460.0f) - 60.0f;
        float c2 = fmodf(fr * 0.22f + 200.0f, 460.0f) - 60.0f;
        drawCloud(c1, 55.0f);
        drawCloud(c2, 110.0f);
    } else if (type == 2) {
        drawCloud(260.0f, 45.0f);
        drawCloud(310.0f, 55.0f);
        for (int i = 0; i < 14; i++) {
            float rx = 265.0f + (i * 8) % 95;
            float ry = 85.0f + fmodf(fr * 3.5f + i * 23.0f, 140.0f);
            C2D_DrawRectSolid(rx, ry, 0, 2, 8, C2D_Color32(90, 175, 255, 255));
        }
    } else {
        drawCloud(275.0f, 50.0f);
        for (int i = 0; i < 14; i++) {
            float sx = 265.0f + (i * 9) % 95 + sinf(fr * 0.05f + i) * 4.0f;
            float sy = 85.0f + fmodf(fr * 1.4f + i * 19.0f, 140.0f);
            C2D_DrawRectSolid(sx, sy, 0, 4, 4, C2D_Color32(255, 255, 255, 255));
        }
    }
}
int main(int argc, char* argv[]) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    SOC_buffer = (u32*)memalign(SOC_ALIGN, SOC_BUFFERSIZE);
    if (SOC_buffer) socInit(SOC_buffer, SOC_BUFFERSIZE);

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf dynBuf = C2D_TextBufNew(4096);

    u32 cBotBg  = C2D_Color32(26, 30, 44, 255);
    u32 cKey    = C2D_Color32(52, 60, 82, 255);
    u32 cBlue   = C2D_Color32(45, 125, 220, 255);
    u32 cGreen  = C2D_Color32(34, 165, 95, 255);
    u32 cOrange = C2D_Color32(215, 120, 40, 255);
    u32 cRed    = C2D_Color32(195, 55, 65, 255);
    u32 cWhite  = C2D_Color32(255, 255, 255, 255);

    const char* rowsLow[4] = {"1234567890", "azertyuiop", "qsdfghjklm", "wxcvbn-'.!"};
    const char* rowsUp[4]  = {"1234567890", "AZERTYUIOP", "QSDFGHJKLM", "WXCVBN-'.!"};
    int kbMode = 0;
    bool maj = true;
    char kbBuf[40] = "";
    int fr = 0;
    bool firstFetch = true;

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        touchPosition tc;
        hidTouchRead(&tc);

        if (kDown & KEY_START) break;
        fr++;

        if (firstFetch && fr == 5) {
            firstFetch = false;
            fetchWeather(city);
        }

        if (kDown & KEY_TOUCH) {
            if (kbMode == 0) {
                // Villes rapides
                if (tc.py >= 48 && tc.py <= 84) {
                    if (tc.px >= 15 && tc.px <= 155)      { strcpy(city, "Marseille"); fetchWeather(city); }
                    else if (tc.px >= 165 && tc.px <= 305) { strcpy(city, "Paris");     fetchWeather(city); }
                } else if (tc.py >= 92 && tc.py <= 128) {
                    if (tc.px >= 15 && tc.px <= 155)      { strcpy(city, "Lyon");      fetchWeather(city); }
                    else if (tc.px >= 165 && tc.px <= 305) { strcpy(city, "Tokyo");     fetchWeather(city); }
                }
                // Bouton SEARCH CITY
                else if (tc.px >= 15 && tc.px <= 305 && tc.py >= 140 && tc.py <= 180) {
                    kbMode = 1; kbBuf[0] = '\0'; maj = true;
                }
            } else {
                int len = strlen(kbBuf);
                if (tc.py >= 45 && tc.py <= 190 && tc.px >= 5 && tc.px <= 315) {
                    int r = (tc.py - 45) / 37;
                    int c = (tc.px - 5) / 31;
                    if (r >= 0 && r < 4 && c >= 0 && c < 10 && len < 32) {
                        const char* src = maj ? rowsUp[r] : rowsLow[r];
                        kbBuf[len] = src[c];
                        kbBuf[len + 1] = '\0';
                        maj = false;
                    }
                } else if (tc.py >= 195 && tc.py <= 233) {
                    if (tc.px >= 5 && tc.px <= 55) maj = !maj;
                    else if (tc.px >= 60 && tc.px <= 155 && len < 32) { kbBuf[len] = ' '; kbBuf[len + 1] = '\0'; maj = true; }
                    else if (tc.px >= 160 && tc.px <= 210 && len > 0) { kbBuf[len - 1] = '\0'; }
                    else if (tc.px >= 215 && tc.px <= 262) { kbMode = 0; }
                    else if (tc.px >= 267 && tc.px <= 315) {
                        if (len > 0) { strcpy(city, kbBuf); fetchWeather(city); }
                        kbMode = 0;
                    }
                }
            }
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(dynBuf);

        // --- ÉCRAN DU HAUT ---
        u32 skyCol = (weatherType == 0) ? C2D_Color32(55, 145, 230, 255) :
                     (weatherType == 1) ? C2D_Color32(105, 125, 150, 255) :
                     (weatherType == 2) ? C2D_Color32(45, 65, 95, 255) : C2D_Color32(130, 155, 185, 255);
        C2D_TargetClear(top, skyCol);
        C2D_SceneBegin(top);

        drawWeatherScene(weatherType, fr);
        C2D_DrawRectSolid(0, 212, 0, 400, 28, C2D_Color32(20, 25, 38, 180));

        C2D_Text tCity, tTemp, tCond, tWind, tHum, tStat;
        C2D_TextParse(&tCity, dynBuf, city);
        C2D_TextParse(&tTemp, dynBuf, tempText);
        C2D_TextParse(&tCond, dynBuf, condText);
        C2D_TextParse(&tWind, dynBuf, windText);
        C2D_TextParse(&tHum,  dynBuf, humText);
        C2D_TextParse(&tStat, dynBuf, statusMsg);
        C2D_TextOptimize(&tCity); C2D_TextOptimize(&tTemp); C2D_TextOptimize(&tCond);
        C2D_TextOptimize(&tWind); C2D_TextOptimize(&tHum);  C2D_TextOptimize(&tStat);

        C2D_DrawText(&tCity, C2D_WithColor, 20.0f, 22.0f, 0.5f, 1.05f, 1.05f, cWhite);
        C2D_DrawText(&tTemp, C2D_WithColor, 20.0f, 65.0f, 0.5f, 1.55f, 1.55f, cWhite);
        C2D_DrawText(&tCond, C2D_WithColor, 20.0f, 122.0f, 0.5f, 0.68f, 0.68f, cWhite);
        C2D_DrawText(&tWind, C2D_WithColor, 20.0f, 152.0f, 0.5f, 0.55f, 0.55f, cWhite);
        C2D_DrawText(&tHum,  C2D_WithColor, 20.0f, 174.0f, 0.5f, 0.55f, 0.55f, cWhite);
        C2D_DrawText(&tStat, C2D_WithColor, 14.0f, 218.0f, 0.5f, 0.45f, 0.45f, C2D_Color32(220,235,255,255));

        // --- ÉCRAN TACTILE DU BAS ---
        C2D_TargetClear(bot, cBotBg);
        C2D_SceneBegin(bot);

        if (kbMode == 0) {
            C2D_Text tHead, tM, tP, tL, tT, tSearch, tExit;
            C2D_TextParse(&tHead, dynBuf, "Weather3DS - Select a City");
            C2D_TextParse(&tM, dynBuf, "Marseille"); C2D_TextParse(&tP, dynBuf, "Paris");
            C2D_TextParse(&tL, dynBuf, "Lyon");      C2D_TextParse(&tT, dynBuf, "Tokyo");
            C2D_TextParse(&tSearch, dynBuf, "SEARCH CITY");
            C2D_TextParse(&tExit, dynBuf, "Press START to exit");
            C2D_TextOptimize(&tHead); C2D_TextOptimize(&tM); C2D_TextOptimize(&tP);
            C2D_TextOptimize(&tL); C2D_TextOptimize(&tT); C2D_TextOptimize(&tSearch); C2D_TextOptimize(&tExit);

            C2D_DrawText(&tHead, C2D_WithColor | C2D_AlignCenter, 160.0f, 16.0f, 0.5f, 0.55f, 0.55f, cWhite);
            C2D_DrawRectSolid(15, 48, 0, 140, 36, cBlue);   C2D_DrawText(&tM, C2D_WithColor | C2D_AlignCenter, 85.0f, 57.0f, 0.5f, 0.55f, 0.55f, cWhite);
            C2D_DrawRectSolid(165, 48, 0, 140, 36, cBlue);  C2D_DrawText(&tP, C2D_WithColor | C2D_AlignCenter, 235.0f, 57.0f, 0.5f, 0.55f, 0.55f, cWhite);
            C2D_DrawRectSolid(15, 92, 0, 140, 36, cBlue);   C2D_DrawText(&tL, C2D_WithColor | C2D_AlignCenter, 85.0f, 101.0f, 0.5f, 0.55f, 0.55f, cWhite);
            C2D_DrawRectSolid(165, 92, 0, 140, 36, cBlue);  C2D_DrawText(&tT, C2D_WithColor | C2D_AlignCenter, 235.0f, 101.0f, 0.5f, 0.55f, 0.55f, cWhite);
            C2D_DrawRectSolid(15, 140, 0, 290, 40, cGreen); C2D_DrawText(&tSearch, C2D_WithColor | C2D_AlignCenter, 160.0f, 151.0f, 0.5f, 0.62f, 0.62f, cWhite);
            C2D_DrawText(&tExit, C2D_WithColor | C2D_AlignCenter, 160.0f, 205.0f, 0.5f, 0.45f, 0.45f, C2D_Color32(160,170,190,255));
        } else {
            C2D_DrawRectSolid(8, 8, 0, 304, 30, C2D_Color32(18, 20, 30, 255));
            char disp[50]; snprintf(disp, sizeof(disp), "%s_", kbBuf);
            C2D_Text tIn; C2D_TextParse(&tIn, dynBuf, disp); C2D_TextOptimize(&tIn);
            C2D_DrawText(&tIn, C2D_WithColor, 14.0f, 15.0f, 0.5f, 0.50f, 0.50f, cWhite);

            for (int r = 0; r < 4; r++) {
                const char* src = maj ? rowsUp[r] : rowsLow[r];
                for (int c = 0; c < 10; c++) {
                    float kx = 5.0f + c * 31.0f, ky = 45.0f + r * 37.0f;
                    C2D_DrawRectSolid(kx, ky, 0, 29, 34, cKey);
                    char ch[2] = {src[c], '\0'};
                    C2D_Text tK; C2D_TextParse(&tK, dynBuf, ch); C2D_TextOptimize(&tK);
                    C2D_DrawText(&tK, C2D_WithColor | C2D_AlignCenter, kx + 14.5f, ky + 9.0f, 0.5f, 0.55f, 0.55f, cWhite);
                }
            }
            C2D_Text tMaj, tSpc, tDel, tCan, tOk;
            C2D_TextParse(&tMaj, dynBuf, "MAJ"); C2D_TextParse(&tSpc, dynBuf, "SPACE");
            C2D_TextParse(&tDel, dynBuf, "DEL"); C2D_TextParse(&tCan, dynBuf, "X"); C2D_TextParse(&tOk, dynBuf, "OK");
            C2D_TextOptimize(&tMaj); C2D_TextOptimize(&tSpc); C2D_TextOptimize(&tDel); C2D_TextOptimize(&tCan); C2D_TextOptimize(&tOk);

            C2D_DrawRectSolid(5, 195, 0, 50, 38, maj ? cBlue : cKey); C2D_DrawText(&tMaj, C2D_WithColor | C2D_AlignCenter, 30, 206, 0.5f, 0.48f, 0.48f, cWhite);
            C2D_DrawRectSolid(60, 195, 0, 95, 38, cKey);               C2D_DrawText(&tSpc, C2D_WithColor | C2D_AlignCenter, 107.5f, 206, 0.5f, 0.48f, 0.48f, cWhite);
            C2D_DrawRectSolid(160, 195, 0, 50, 38, cOrange);           C2D_DrawText(&tDel, C2D_WithColor | C2D_AlignCenter, 185, 206, 0.5f, 0.48f, 0.48f, cWhite);
            C2D_DrawRectSolid(215, 195, 0, 47, 38, cRed);              C2D_DrawText(&tCan, C2D_WithColor | C2D_AlignCenter, 238.5f, 206, 0.5f, 0.52f, 0.52f, cWhite);
            C2D_DrawRectSolid(267, 195, 0, 48, 38, cGreen);            C2D_DrawText(&tOk, C2D_WithColor | C2D_AlignCenter, 291, 206, 0.5f, 0.52f, 0.52f, cWhite);
        }

        C3D_FrameEnd(0);
    }

    if (SOC_buffer) { socExit(); free(SOC_buffer); }
    C2D_TextBufDelete(dynBuf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
