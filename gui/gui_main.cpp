#include "raylib.h"

#include <fstream>
#include <iostream>
#include <string>

#include "BrowserSession.hpp"
#include "FileStore.hpp"

namespace {

const Color COL_BG = {235, 238, 244, 255};
const Color COL_TABBAR = {214, 220, 230, 255};
const Color COL_TOOLBAR = {248, 249, 252, 255};
const Color COL_WHITE = {255, 255, 255, 255};
const Color COL_PAGE_ALT = {247, 249, 252, 255};
const Color COL_INPUT = {238, 241, 247, 255};
const Color COL_BORDER = {205, 212, 224, 255};
const Color COL_BORDER_HOVER = {160, 172, 192, 255};
const Color COL_TEXT = {32, 37, 48, 255};
const Color COL_MUTED = {105, 114, 130, 255};
const Color COL_ACCENT = {49, 110, 240, 255};
const Color COL_ACCENT_DARK = {38, 94, 214, 255};
const Color COL_GREEN = {34, 150, 94, 255};
const Color COL_YELLOW = {166, 112, 12, 255};
const Color COL_RED = {200, 48, 48, 255};
const Color COL_BUTTON = {231, 235, 244, 255};
const Color COL_BUTTON_HOVER = {216, 223, 236, 255};
const Color COL_PANEL = {250, 251, 253, 255};

Font fontRegular;
Font fontBold;
bool fontsLoaded = false;

float uiMeasure(const char* text, float size, bool bold = false) {
    Font font = fontsLoaded ? (bold ? fontBold : fontRegular) : GetFontDefault();
    return MeasureTextEx(font, text, size, 0.5f).x;
}

void uiText(const char* text, float x, float y, float size, Color color, bool bold = false) {
    Font font = fontsLoaded ? (bold ? fontBold : fontRegular) : GetFontDefault();
    DrawTextEx(font, text, {x, y}, size, 0.5f, color);
}

bool fileExists(const char* path) {
    std::ifstream in(path);
    return in.good();
}

void loadFonts() {
    const char* regularPaths[] = {
        "/usr/share/fonts/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
    };
    const char* boldPaths[] = {
        "/usr/share/fonts/noto/NotoSans-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
    };
    for (int i = 0; i < 3; ++i) {
        if (!fileExists(regularPaths[i]) || !fileExists(boldPaths[i])) continue;
        fontRegular = LoadFontEx(regularPaths[i], 40, nullptr, 0);
        fontBold = LoadFontEx(boldPaths[i], 40, nullptr, 0);
        fontsLoaded = fontRegular.texture.id != 0 && fontBold.texture.id != 0;
        if (fontsLoaded) {
            SetTextureFilter(fontRegular.texture, TEXTURE_FILTER_BILINEAR);
            SetTextureFilter(fontBold.texture, TEXTURE_FILTER_BILINEAR);
            return;
        }
    }
}

struct Field {
    std::string value;
};

class CaptureBuffer : public std::streambuf {
public:
    std::string text;
protected:
    int overflow(int ch) override {
        if (ch != -1) text.push_back((char)ch);
        return ch;
    }
    std::streamsize xsputn(const char* data, std::streamsize count) override {
        text.append(data, (size_t)count);
        return count;
    }
};

class CaptureStream : public std::ostream {
public:
    CaptureBuffer buffer;
    CaptureStream() : std::ostream(&buffer) {}
    std::string str() const { return buffer.text; }
};

enum InspectorView { DATA_HISTORY, DATA_CACHE, DATA_GRAPH };

browser::BrowserSession session(5);
browser::FileStore store("data/state.txt");

bool inspectorOpen = false;
int inspectorView = DATA_HISTORY;
std::string statusMessage = "Ready.";
bool statusError = false;
std::string pageText = "This simulated page is ready. Type a URL above and press Enter.";
std::string pageBadge = "READY";
Color pageBadgeColor = COL_ACCENT;
std::string searchResult;
std::string graphOutput;
int historyScroll = 0;
int graphScroll = 0;

Field urlField, searchField, fromField, toField;
Field linkFromField, linkToField, crawlStartField, crawlDepthField;
Field* focusedField = nullptr;

std::string* tabSnapshot = nullptr;
int tabSnapshotCount = 0;
int activeTabIndex = 0;
browser::AVLTree::Visit* visitSnapshot = nullptr;
int visitSnapshotCount = 0;
browser::LfuCache::CacheInfo* cacheSnapshot = nullptr;
int cacheSnapshotCount = 0;

bool isSpace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

std::string trim(const std::string& text) {
    int begin = 0;
    int end = (int)text.size();
    while (begin < end && isSpace(text[begin])) ++begin;
    while (end > begin && isSpace(text[end - 1])) --end;
    return text.substr(begin, end - begin);
}

bool validUrlToken(const std::string& url) {
    if (url.empty()) return false;
    for (int i = 0; i < (int)url.size(); ++i) {
        if (isSpace(url[i])) return false;
    }
    return true;
}

bool parseLongLong(const std::string& text, long long& value) {
    std::string clean = trim(text);
    if (clean.empty()) return false;
    int index = 0;
    bool negative = false;
    if (clean[index] == '-' || clean[index] == '+') {
        negative = clean[index] == '-';
        ++index;
    }
    if (index >= (int)clean.size()) return false;
    long long result = 0;
    for (; index < (int)clean.size(); ++index) {
        char ch = clean[index];
        if (ch < '0' || ch > '9') return false;
        int digit = ch - '0';
        if (result > (9223372036854775807LL - digit) / 10) return false;
        result = result * 10 + digit;
    }
    value = negative ? -result : result;
    return true;
}

std::string hostOf(const std::string& url) {
    int start = 0;
    int scheme = (int)url.find("://");
    if (scheme >= 0) start = scheme + 3;
    int end = start;
    while (end < (int)url.size() && url[end] != '/' && url[end] != ':' && url[end] != '?') ++end;
    if (end <= start) return url;
    return url.substr(start, end - start);
}

void setStatus(const std::string& message, bool error = false) {
    statusMessage = message;
    statusError = error;
}

void clearSnapshots() {
    delete[] tabSnapshot;
    delete[] visitSnapshot;
    delete[] cacheSnapshot;
    tabSnapshot = nullptr;
    visitSnapshot = nullptr;
    cacheSnapshot = nullptr;
}

void refreshSnapshots() {
    clearSnapshots();
    tabSnapshotCount = session.tabCount();
    if (tabSnapshotCount > 0) {
        tabSnapshot = new std::string[tabSnapshotCount];
        tabSnapshotCount = session.tabs().fillArray(tabSnapshot, tabSnapshotCount);
        activeTabIndex = session.tabs().cursorIndex();
    } else {
        activeTabIndex = 0;
    }
    visitSnapshot = session.history().snapshot(visitSnapshotCount);
    cacheSnapshot = session.cache().snapshot(cacheSnapshotCount);
}

bool hovered(Rectangle rect) {
    return CheckCollisionPointRec(GetMousePosition(), rect);
}

bool clicked() {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool drawButton(Rectangle rect, const char* label, bool primary = false, bool selected = false) {
    bool over = hovered(rect);
    Color fill = COL_BUTTON;
    Color textColor = COL_TEXT;
    if (primary || selected) {
        fill = over ? COL_ACCENT_DARK : COL_ACCENT;
        textColor = COL_WHITE;
    } else if (over) {
        fill = COL_BUTTON_HOVER;
    }
    DrawRectangleRounded(rect, 0.25f, 8, fill);
    float fontSize = 17;
    float textWidth = uiMeasure(label, fontSize, true);
    uiText(label, rect.x + (rect.width - textWidth) / 2,
           rect.y + (rect.height - fontSize) / 2 - 1, fontSize, textColor, true);
    return over && clicked();
}

bool drawArrowButton(Rectangle rect, bool left) {
    bool over = hovered(rect);
    DrawRectangleRounded(rect, 0.3f, 8, over ? COL_BUTTON_HOVER : COL_BUTTON);
    float midY = rect.y + rect.height / 2;
    if (left) {
        DrawLineEx({rect.x + 22, rect.y + 9}, {rect.x + 12, midY}, 2.2f, COL_TEXT);
        DrawLineEx({rect.x + 22, rect.y + rect.height - 9}, {rect.x + 12, midY}, 2.2f, COL_TEXT);
    } else {
        DrawLineEx({rect.x + 12, rect.y + 9}, {rect.x + 22, midY}, 2.2f, COL_TEXT);
        DrawLineEx({rect.x + 12, rect.y + rect.height - 9}, {rect.x + 22, midY}, 2.2f, COL_TEXT);
    }
    return over && clicked();
}

void drawField(Field& field, Rectangle rect, const char* placeholder) {
    bool over = hovered(rect);
    if (over && clicked()) focusedField = &field;
    bool focused = focusedField == &field;

    DrawRectangleRounded(rect, 0.35f, 10, COL_INPUT);
    Color border = focused ? COL_ACCENT : (over ? COL_BORDER_HOVER : COL_BORDER);
    DrawRectangleRoundedLines(rect, 0.35f, 10, border);

    float fontSize = 16;
    BeginScissorMode((int)rect.x + 4, (int)rect.y + 2, (int)rect.width - 8, (int)rect.height - 4);
    const char* shown = field.value.empty() ? placeholder : field.value.c_str();
    uiText(shown, rect.x + 12, rect.y + (rect.height - fontSize) / 2 - 1, fontSize,
           field.value.empty() ? COL_MUTED : COL_TEXT);
    if (focused && ((int)(GetTime() * 2.0) % 2 == 0)) {
        float textWidth = uiMeasure(field.value.c_str(), fontSize);
        DrawRectangle((int)rect.x + 14 + (int)textWidth, (int)rect.y + 8, 2,
                      (int)rect.height - 16, COL_TEXT);
    }
    EndScissorMode();
}

void applyScroll(int& scroll, Rectangle area, int total, int visible) {
    if (hovered(area)) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) scroll -= (int)wheel * 3;
    }
    int maxScroll = total - visible;
    if (maxScroll < 0) maxScroll = 0;
    if (scroll < 0) scroll = 0;
    if (scroll > maxScroll) scroll = maxScroll;
}

void drawScrollbar(Rectangle area, int scroll, int total, int visible) {
    if (total <= visible) return;
    int maxScroll = total - visible;
    float thumbHeight = area.height * ((float)visible / (float)total);
    if (thumbHeight < 24.0f) thumbHeight = 24.0f;
    float travel = area.height - thumbHeight;
    float thumbY = area.y + (maxScroll > 0 ? travel * ((float)scroll / (float)maxScroll) : 0.0f);
    DrawRectangleRounded({area.x + area.width - 6, area.y, 4, area.height}, 0.5f, 4, COL_BUTTON);
    DrawRectangleRounded({area.x + area.width - 6, thumbY, 4, thumbHeight}, 0.5f, 4, COL_ACCENT);
}

int countLines(const std::string& text) {
    if (text.empty()) return 0;
    int lines = 1;
    for (int i = 0; i < (int)text.size(); ++i) {
        if (text[i] == '\n') ++lines;
    }
    return lines;
}

void drawOutputLines(const std::string& text, Rectangle area, int scroll) {
    int lineHeight = 20;
    int visible = (int)area.height / lineHeight;
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    int lineIndex = 0;
    int start = 0;
    int y = (int)area.y;
    for (int i = 0; i < (int)text.size(); ++i) {
        if (text[i] != '\n' && i != (int)text.size() - 1) continue;
        int end = text[i] == '\n' ? i : i + 1;
        if (lineIndex >= scroll && lineIndex < scroll + visible) {
            uiText(text.substr(start, end - start).c_str(), area.x, (float)y, 15, COL_TEXT);
            y += lineHeight;
        }
        ++lineIndex;
        start = i + 1;
    }
    EndScissorMode();
}

void showPage(const std::string& page, bool hit) {
    pageText = page;
    pageBadge = hit ? "CACHE HIT" : "CACHE MISS";
    pageBadgeColor = hit ? COL_GREEN : COL_YELLOW;
}

void showTabPage() {
    urlField.value = session.activeUrl();
    pageText = "page body of " + session.activeUrl();
    pageBadge = "TAB";
    pageBadgeColor = COL_ACCENT;
    refreshSnapshots();
}

void loadDataset() {
    std::ifstream in("data/dataset.txt");
    if (!in.is_open()) {
        setStatus("Could not open data/dataset.txt", true);
        return;
    }
    int records = 0;
    std::string type;
    while (in >> type) {
        if (type == "VISIT") {
            long long time = 0;
            std::string url;
            if (!(in >> time >> url)) break;
            session.history().importVisit(time, url);
            session.graph().addPage(url);
            ++records;
        } else if (type == "LINK") {
            std::string from, to;
            if (!(in >> from >> to)) break;
            session.graph().addPage(from);
            session.graph().addPage(to);
            session.graph().addLink(from, to);
            ++records;
        } else {
            std::string remainder;
            std::getline(in, remainder);
        }
    }
    refreshSnapshots();
    setStatus("Dataset loaded: " + std::to_string(records) + " records");
}

void openUrl() {
    if (!validUrlToken(urlField.value)) {
        setStatus("Invalid URL, enter a value without spaces.", true);
        return;
    }
    std::string page;
    bool hit = false;
    if (!session.openUrl(urlField.value, page, hit)) {
        setStatus("Could not open URL.", true);
        return;
    }
    showPage(page, hit);
    setStatus(std::string(hit ? "[cache hit] " : "[cache miss] ") + urlField.value);
    refreshSnapshots();
}

void navigate(bool forward) {
    std::string page;
    bool hit = false;
    bool moved = forward ? session.forward(page, hit) : session.back(page, hit);
    if (!moved) {
        setStatus(forward ? "No newer page." : "No older page.", true);
        return;
    }
    urlField.value = session.activeUrl();
    showPage(page, hit);
    setStatus(std::string(forward ? "Went forward to " : "Went back to ") + session.activeUrl());
    refreshSnapshots();
}

void openNewTab(bool blank) {
    std::string url = blank ? "" : urlField.value;
    if (!url.empty() && !validUrlToken(url)) {
        setStatus("Invalid URL.", true);
        return;
    }
    std::string page;
    bool hit = false;
    session.newTab(url, page, hit);
    if (url.empty()) {
        urlField.value = "";
        pageText = "This simulated page is ready. Type a URL above and press Enter.";
        pageBadge = "NEW TAB";
        pageBadgeColor = COL_ACCENT;
        setStatus("Opened a blank tab.");
    } else {
        showPage(page, hit);
        setStatus("Opened new tab: " + session.activeUrl());
    }
    refreshSnapshots();
}

void closeCurrentTab() {
    if (!session.closeTab()) {
        setStatus("Cannot close the last tab.", true);
        return;
    }
    showTabPage();
    setStatus("Closed current tab.");
}

void selectTab(int index) {
    session.tabs().moveCursor(index);
    showTabPage();
    setStatus("Active tab: " + session.activeUrl());
}

void searchHistory() {
    long long time = 0;
    if (session.history().searchByUrl(trim(searchField.value), time)) {
        searchResult = "Latest visit: " + std::to_string(time);
        setStatus("Found in hash table.");
    } else {
        searchResult = "URL not found in history.";
        setStatus("URL not found in history.", true);
    }
}

void deleteRange() {
    long long from = 0, to = 0;
    if (!parseLongLong(fromField.value, from) || !parseLongLong(toField.value, to)) {
        setStatus("Invalid time range, numbers expected.", true);
        return;
    }
    int removed = session.history().deleteRange(from, to);
    historyScroll = 0;
    refreshSnapshots();
    setStatus("Removed " + std::to_string(removed) + " history visits.");
}

void addLink() {
    std::string from = trim(linkFromField.value);
    std::string to = trim(linkToField.value);
    if (!validUrlToken(from) || !validUrlToken(to)) {
        setStatus("Invalid page URL.", true);
        return;
    }
    session.graph().addPage(from);
    session.graph().addPage(to);
    setStatus(session.graph().addLink(from, to) ? "Link added." : "Link already exists.");
}

void crawlGraph() {
    std::string start = trim(crawlStartField.value);
    long long depth = 0;
    if (!validUrlToken(start) || !parseLongLong(crawlDepthField.value, depth) ||
        depth < 0 || depth > 50) {
        setStatus("Invalid crawl input.", true);
        return;
    }
    if (!session.graph().hasPage(start)) {
        setStatus("Page not in graph.", true);
        return;
    }
    CaptureStream out;
    int visited = session.graph().crawlBfs(start, (int)depth, out);
    graphOutput = out.str();
    graphScroll = 0;
    setStatus("BFS visited " + std::to_string(visited) + " pages.");
}

void rankPages() {
    CaptureStream out;
    session.graph().printByIncoming(out);
    graphOutput = out.str();
    graphScroll = 0;
    setStatus("Ranked pages by incoming links.");
}

void saveState() {
    bool saved = store.save(session);
    setStatus(saved ? "State saved to data/state.txt" : "Could not save state.", !saved);
}

void loadState() {
    if (!store.load(session)) {
        setStatus("Could not load state.", true);
        return;
    }
    refreshSnapshots();
    setStatus("State loaded from data/state.txt");
}

void handleInput() {
    if (focusedField == nullptr || (focusedField != &urlField && !inspectorOpen)) {
        focusedField = nullptr;
        while (GetCharPressed() > 0) {}
    } else {
        int ch = 0;
        while ((ch = GetCharPressed()) > 0) {
            if (ch >= 32 && ch < 127) focusedField->value.push_back((char)ch);
        }
        if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
            if (!focusedField->value.empty()) focusedField->value.pop_back();
        }
    }
    if (!IsKeyPressed(KEY_ENTER) && !IsKeyPressed(KEY_KP_ENTER)) return;
    if (focusedField == &urlField) openUrl();
    else if (focusedField == &searchField) searchHistory();
    else if (focusedField == &fromField || focusedField == &toField) deleteRange();
    else if (focusedField == &linkFromField || focusedField == &linkToField) addLink();
    else if (focusedField == &crawlStartField || focusedField == &crawlDepthField) crawlGraph();
}

void drawTabStrip() {
    DrawRectangle(0, 0, 1280, 44, COL_TABBAR);
    DrawRectangle(0, 43, 1280, 1, COL_BORDER);

    int shown = tabSnapshotCount < 5 ? tabSnapshotCount : 5;
    int tabWidth = 206;
    int tabClick = -1;
    bool closeClick = false;
    for (int i = 0; i < shown; ++i) {
        Rectangle rect = {10.0f + i * (tabWidth + 4.0f), 6, (float)tabWidth, 38};
        bool active = i == activeTabIndex;
        bool over = hovered(rect);
        DrawRectangleRounded(rect, 0.18f, 8,
                             active ? COL_WHITE : (over ? COL_BUTTON_HOVER : COL_TABBAR));
        if (active) {
            DrawRectangle((int)rect.x + 2, (int)rect.y + (int)rect.height - 2,
                          (int)rect.width - 4, 3, COL_WHITE);
        }

        int closeSpace = active ? 26 : 0;
        BeginScissorMode((int)rect.x + 8, (int)rect.y, (int)rect.width - 16 - closeSpace, 38);
        uiText(tabSnapshot[i].c_str(), rect.x + 12, rect.y + 10, 15, COL_TEXT, active);
        EndScissorMode();

        if (active) {
            Rectangle closeRect = {rect.x + rect.width - 26, rect.y + 10, 18, 18};
            bool closeOver = hovered(closeRect);
            if (closeOver) DrawCircle((int)(closeRect.x + 9), (int)(closeRect.y + 9), 9, COL_BUTTON_HOVER);
            DrawLineEx({closeRect.x + 5, closeRect.y + 5}, {closeRect.x + 13, closeRect.y + 13}, 1.6f, COL_MUTED);
            DrawLineEx({closeRect.x + 13, closeRect.y + 5}, {closeRect.x + 5, closeRect.y + 13}, 1.6f, COL_MUTED);
            if (closeOver && clicked()) closeClick = true;
        }
        if (over && clicked() && !closeClick) tabClick = i;
    }
    if (closeClick) closeCurrentTab();
    else if (tabClick >= 0) selectTab(tabClick);

    Rectangle plusRect = {10.0f + shown * (tabWidth + 4.0f), 6, 34, 34};
    bool plusOver = hovered(plusRect);
    DrawRectangleRounded(plusRect, 0.25f, 8, plusOver ? COL_BUTTON_HOVER : COL_TABBAR);
    float cx = plusRect.x + plusRect.width / 2;
    float cy = plusRect.y + plusRect.height / 2;
    DrawLineEx({cx - 6, cy}, {cx + 6, cy}, 2.0f, COL_MUTED);
    DrawLineEx({cx, cy - 6}, {cx, cy + 6}, 2.0f, COL_MUTED);
    if (plusOver && clicked()) openNewTab(true);

    float brandWidth = uiMeasure("Browser", 15, true);
    uiText("Browser", 1266 - brandWidth, 12, 15, COL_MUTED, true);
}

void drawToolbar() {
    DrawRectangle(0, 44, 1280, 52, COL_TOOLBAR);
    DrawRectangle(0, 95, 1280, 1, COL_BORDER);
    if (drawArrowButton({12, 53, 34, 34}, true)) navigate(false);
    if (drawArrowButton({52, 53, 34, 34}, false)) navigate(true);
    drawField(urlField, {98, 52, 1050, 36}, "Search or enter URL");
    if (drawButton({1158, 53, 110, 34}, inspectorOpen ? "Close data" : "Data panel", inspectorOpen)) {
        inspectorOpen = !inspectorOpen;
        focusedField = nullptr;
    }
}

void drawHistoryPanel(Rectangle area) {
    uiText(("AVL tree: " + std::to_string(session.history().size()) +
            " visits, height " + std::to_string(session.history().height())).c_str(),
           area.x, area.y + 6, 15, COL_MUTED);
    drawField(searchField, {area.x, area.y + 30, 300, 32}, "Search URL");
    if (drawButton({area.x + 308, area.y + 30, 138, 32}, "Search", true)) searchHistory();
    if (!searchResult.empty()) uiText(searchResult.c_str(), area.x, area.y + 68, 15, COL_TEXT);
    drawField(fromField, {area.x, area.y + 90, 142, 32}, "From time");
    drawField(toField, {area.x + 150, area.y + 90, 142, 32}, "To time");
    if (drawButton({area.x + 300, area.y + 90, 146, 32}, "Delete")) deleteRange();

    Rectangle listPanel = {area.x, area.y + 132, area.width, area.height - 132};
    DrawRectangleRounded(listPanel, 0.02f, 6, COL_WHITE);
    DrawRectangleRoundedLines(listPanel, 0.02f, 6, COL_BORDER);
    uiText("Time", area.x + 10, area.y + 140, 13, COL_MUTED, true);
    uiText("URL (newest first)", area.x + 150, area.y + 140, 13, COL_MUTED, true);

    Rectangle listArea = {area.x + 6, area.y + 160, area.width - 12, area.height - 168};
    int rowHeight = 24;
    int visible = (int)listArea.height / rowHeight;
    applyScroll(historyScroll, listArea, visitSnapshotCount, visible);
    BeginScissorMode((int)listArea.x, (int)listArea.y, (int)listArea.width - 8, (int)listArea.height);
    if (visitSnapshotCount == 0) uiText("History is empty.", listArea.x + 6, listArea.y + 4, 15, COL_MUTED);
    for (int row = 0; row < visible; ++row) {
        int index = visitSnapshotCount - 1 - (historyScroll + row);
        if (index < 0) break;
        int y = (int)listArea.y + row * rowHeight;
        if (row % 2 == 0) DrawRectangle((int)listArea.x, y - 2, (int)listArea.width - 8, rowHeight - 1, COL_PAGE_ALT);
        uiText(std::to_string(visitSnapshot[index].time).c_str(), listArea.x + 6, (float)y, 14, COL_YELLOW);
        BeginScissorMode((int)listArea.x + 130, y - 1, (int)listArea.width - 144, rowHeight);
        uiText(visitSnapshot[index].url.c_str(), listArea.x + 132, (float)y, 14, COL_TEXT);
        EndScissorMode();
    }
    EndScissorMode();
    drawScrollbar(listArea, historyScroll, visitSnapshotCount, visible);
}

void drawCachePanel(Rectangle area) {
    std::string stats = "Cached " + std::to_string(session.cache().size()) + "/" +
                        std::to_string(session.cache().capacity()) +
                        " | Hits " + std::to_string(session.cache().hits()) +
                        " | Misses " + std::to_string(session.cache().misses()) +
                        " | Evict " + std::to_string(session.cache().evictions());
    uiText(stats.c_str(), area.x, area.y + 8, 15, COL_MUTED);
    if (drawButton({area.x + 326, area.y + 2, 120, 30}, "Clear cache")) {
        session.cache().clear();
        session.cache().resetStats();
        refreshSnapshots();
        setStatus("Cache cleared.");
    }

    Rectangle listPanel = {area.x, area.y + 42, area.width, area.height - 42};
    DrawRectangleRounded(listPanel, 0.02f, 6, COL_WHITE);
    DrawRectangleRoundedLines(listPanel, 0.02f, 6, COL_BORDER);
    uiText("Cached pages (least frequently used is evicted first)",
           area.x + 10, area.y + 50, 13, COL_MUTED, true);
    BeginScissorMode((int)area.x + 4, (int)area.y + 72, (int)area.width - 8, (int)area.height - 78);
    if (cacheSnapshotCount == 0) uiText("Cache is empty.", area.x + 10, area.y + 84, 15, COL_MUTED);
    for (int i = 0; i < cacheSnapshotCount; ++i) {
        int y = (int)area.y + 76 + i * 66;
        DrawRectangleRounded({area.x + 8, (float)y, area.width - 16, 56}, 0.08f, 6, COL_PAGE_ALT);
        std::string freq = "x" + std::to_string(cacheSnapshot[i].frequency);
        DrawRectangleRounded({area.x + 16, (float)(y + 13), 50, 28}, 0.3f, 6, COL_ACCENT);
        uiText(freq.c_str(), area.x + 26, (float)(y + 18), 15, COL_WHITE, true);
        BeginScissorMode((int)area.x + 76, y + 4, (int)area.width - 94, 48);
        uiText(cacheSnapshot[i].url.c_str(), area.x + 76, (float)(y + 8), 15, COL_TEXT, true);
        std::string detail = "last used " + std::to_string(cacheSnapshot[i].lastUsed) +
                             " | " + cacheSnapshot[i].content;
        uiText(detail.c_str(), area.x + 76, (float)(y + 31), 13, COL_MUTED);
        EndScissorMode();
    }
    EndScissorMode();
}

void drawGraphPanel(Rectangle area) {
    std::string counts = "Pages " + std::to_string(session.graph().pageCount()) +
                         "   Links " + std::to_string(session.graph().linkCount());
    uiText(counts.c_str(), area.x, area.y + 8, 15, COL_MUTED);
    drawField(linkFromField, {area.x, area.y + 34, area.width, 32}, "From page URL");
    drawField(linkToField, {area.x, area.y + 74, 320, 32}, "To page URL");
    if (drawButton({area.x + 328, area.y + 74, 118, 32}, "Add link", true)) addLink();
    drawField(crawlStartField, {area.x, area.y + 114, 270, 32}, "Crawl start page");
    drawField(crawlDepthField, {area.x + 278, area.y + 114, 70, 32}, "K");
    if (drawButton({area.x + 356, area.y + 114, 90, 32}, "Crawl", true)) crawlGraph();
    if (drawButton({area.x, area.y + 154, 160, 32}, "Rank pages")) rankPages();

    Rectangle outPanel = {area.x, area.y + 196, area.width, area.height - 196};
    DrawRectangleRounded(outPanel, 0.02f, 6, COL_WHITE);
    DrawRectangleRoundedLines(outPanel, 0.02f, 6, COL_BORDER);
    uiText("Crawl / ranking output", area.x + 10, area.y + 204, 13, COL_MUTED, true);
    Rectangle outArea = {area.x + 10, area.y + 228, area.width - 20, area.height - 238};
    int visible = (int)outArea.height / 20;
    applyScroll(graphScroll, outArea, countLines(graphOutput), visible);
    if (graphOutput.empty()) uiText("Add links, then Crawl or Rank.", outArea.x, outArea.y + 2, 14, COL_MUTED);
    else drawOutputLines(graphOutput, outArea, graphScroll);
    drawScrollbar(outArea, graphScroll, countLines(graphOutput), visible);
}

void drawInspector() {
    DrawRectangle(810, 96, 470, 596, COL_PANEL);
    DrawRectangle(810, 96, 1, 596, COL_BORDER);
    uiText("Data Structures", 822, 104, 19, COL_TEXT, true);

    struct PanelTab {
        const char* label;
        int view;
        Rectangle rect;
    };
    PanelTab tabs[3] = {
        {"History", DATA_HISTORY, {822, 140, 142, 32}},
        {"Cache", DATA_CACHE, {972, 140, 142, 32}},
        {"Graph", DATA_GRAPH, {1122, 140, 146, 32}},
    };
    for (int i = 0; i < 3; ++i) {
        if (drawButton(tabs[i].rect, tabs[i].label, false, inspectorView == tabs[i].view)) {
            inspectorView = tabs[i].view;
            focusedField = nullptr;
        }
    }

    const char* titles[3] = {
        "History (AVL tree + hash table)",
        "LFU Cache (hash table + min-heap)",
        "Page graph (directed graph + BFS queue)",
    };
    Rectangle content = {822, 184, 446, 446};
    uiText(titles[inspectorView], content.x, content.y - 4, 15, COL_ACCENT, true);
    Rectangle body = {content.x, content.y + 18, content.width, content.height - 18};
    if (inspectorView == DATA_HISTORY) drawHistoryPanel(body);
    else if (inspectorView == DATA_CACHE) drawCachePanel(body);
    else drawGraphPanel(body);

    DrawRectangle(822, 640, 446, 1, COL_BORDER);
    if (drawButton({822, 648, 142, 30}, "Load dataset")) loadDataset();
    if (drawButton({974, 648, 142, 30}, "Save state")) saveState();
    if (drawButton({1126, 648, 142, 30}, "Load state")) loadState();
}

void drawPageArea(Rectangle area) {
    DrawRectangleRec(area, COL_WHITE);
    if (session.activeUrl() == "about:blank") {
        float centerX = area.x + area.width / 2;
        uiText("New Tab", centerX - uiMeasure("New Tab", 30, true) / 2, area.y + 140, 30, COL_TEXT, true);
        const char* hint = "Type a URL in the address bar and press Enter or click Go.";
        uiText(hint, centerX - uiMeasure(hint, 17) / 2, area.y + 186, 17, COL_MUTED);
        return;
    }

    DrawRectangle((int)area.x, (int)area.y, (int)area.width, 62, COL_PAGE_ALT);
    DrawRectangle((int)area.x, (int)area.y + 61, (int)area.width, 1, COL_BORDER);
    DrawCircle((int)area.x + 34, (int)area.y + 31, 13, COL_ACCENT);
    uiText("P", area.x + 29, area.y + 19, 17, COL_WHITE, true);
    uiText(hostOf(session.activeUrl()).c_str(), area.x + 58, area.y + 19, 19, COL_TEXT, true);

    int badgeWidth = (int)uiMeasure(pageBadge.c_str(), 14, true) + 24;
    if (area.width > 520) {
        DrawRectangleRounded({area.x + area.width - badgeWidth - 24, area.y + 18,
                              (float)badgeWidth, 28}, 0.4f, 8, pageBadgeColor);
        uiText(pageBadge.c_str(), area.x + area.width - badgeWidth - 12, area.y + 24, 14,
               COL_WHITE, true);
    }

    float left = area.x + (area.width > 650 ? 64 : 32);
    float rightLimit = area.x + area.width - (area.width > 650 ? 64 : 32);
    uiText("SIMULATED WEB PAGE", left, area.y + 110, 14, COL_ACCENT, true);
    BeginScissorMode((int)left, (int)area.y + 136, (int)(rightLimit - left), 52);
    uiText(session.activeUrl().c_str(), left, area.y + 136, 28, COL_TEXT, true);
    EndScissorMode();
    uiText(pageText.c_str(), left, area.y + 198, 19, COL_TEXT);

    DrawRectangleRounded({left, area.y + 252, rightLimit - left, 166}, 0.05f, 8, COL_PAGE_ALT);
    DrawRectangleRoundedLines({left, area.y + 252, rightLimit - left, 166}, 0.05f, 8, COL_BORDER);
    uiText("Page body", left + 22, area.y + 272, 16, COL_TEXT, true);
    uiText("The browser backend rendered this page. Back and Forward use two",
           left + 22, area.y + 304, 16, COL_MUTED);
    uiText("stacks, open tabs use a circular list, visits go into the AVL tree,",
           left + 22, area.y + 328, 16, COL_MUTED);
    uiText("and the page body is served from the LFU page cache when available.",
           left + 22, area.y + 352, 16, COL_MUTED);
    std::string stacks = "Back stack: " + std::to_string(session.backStack().size()) +
                         "   Forward stack: " + std::to_string(session.forwardStack().size());
    uiText(stacks.c_str(), left + 22, area.y + 384, 14, COL_ACCENT);
}

void drawStatusBar() {
    DrawRectangle(0, 692, 1280, 28, COL_TOOLBAR);
    DrawRectangle(0, 692, 1280, 1, COL_BORDER);
    BeginScissorMode(14, 696, 800, 22);
    uiText(statusMessage.c_str(), 14, 698, 15, statusError ? COL_RED : COL_GREEN);
    EndScissorMode();

    std::string stats = "Cache " + std::to_string(session.cache().size()) + "/" +
                        std::to_string(session.cache().capacity()) +
                        "   Hits " + std::to_string(session.cache().hits()) +
                        "   Misses " + std::to_string(session.cache().misses()) +
                        "   History " + std::to_string(session.history().size());
    uiText(stats.c_str(), 1266 - uiMeasure(stats.c_str(), 14), 699, 14, COL_MUTED);
}

}  // namespace

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Web Browser Simulator");
    SetTargetFPS(60);
    loadFonts();

    crawlDepthField.value = "2";
    if (store.load(session)) {
        setStatus("Loaded previous state from data/state.txt");
        if (session.activeUrl() != "about:blank") urlField.value = session.activeUrl();
    }
    refreshSnapshots();

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(COL_BG);
        drawTabStrip();
        drawToolbar();
        drawPageArea({0, 96, (float)(inspectorOpen ? 810 : 1280), 596});
        if (inspectorOpen) drawInspector();
        drawStatusBar();
        EndDrawing();
        handleInput();
    }

    store.save(session);
    clearSnapshots();
    if (fontsLoaded) {
        UnloadFont(fontRegular);
        UnloadFont(fontBold);
    }
    CloseWindow();
    return 0;
}
