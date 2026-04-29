#include "framework.h"
#include "mfc_demo.h"
#include "Mahjong.h"

#define MAX_LOADSTRING 100

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

MahjongGame g_game;
COLORREF g_bgColor = RGB(34, 139, 34);
HWND g_hWndMain = nullptr;
HBITMAP g_hOffscreenBitmap = nullptr;
HDC g_hOffscreenDC = nullptr;
int g_cxClient = 0, g_cyClient = 0;
int g_selectedTileIndex = -1;

ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK ConfigDlgProc(HWND, UINT, WPARAM, LPARAM);

void DrawTile(HDC hdc, int x, int y, TileType type, BOOL isBack, BOOL selected);
void DrawGame(HDC hdc);
void InitOffscreenBuffer(HWND hWnd);
void CleanupOffscreenBuffer();
void HandleTileClick(int x, int y);
void PlayerDiscard(int index);
void AITurn();
void CheckGameEnd();

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    CleanupOffscreenBuffer();
    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = nullptr;
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, 1200, 800, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    g_hWndMain = hWnd;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

void InitOffscreenBuffer(HWND hWnd)
{
    RECT rect;
    GetClientRect(hWnd, &rect);
    
    g_cxClient = rect.right - rect.left;
    g_cyClient = rect.bottom - rect.top;

    if (g_hOffscreenBitmap)
    {
        DeleteObject(g_hOffscreenBitmap);
    }
    if (g_hOffscreenDC)
    {
        DeleteDC(g_hOffscreenDC);
    }

    HDC hdc = GetDC(hWnd);
    g_hOffscreenDC = CreateCompatibleDC(hdc);
    g_hOffscreenBitmap = CreateCompatibleBitmap(hdc, g_cxClient, g_cyClient);
    SelectObject(g_hOffscreenDC, g_hOffscreenBitmap);
    ReleaseDC(hWnd, hdc);
}

void CleanupOffscreenBuffer()
{
    if (g_hOffscreenBitmap)
    {
        DeleteObject(g_hOffscreenBitmap);
        g_hOffscreenBitmap = nullptr;
    }
    if (g_hOffscreenDC)
    {
        DeleteDC(g_hOffscreenDC);
        g_hOffscreenDC = nullptr;
    }
}

void DrawTile(HDC hdc, int x, int y, TileType type, BOOL isBack, BOOL selected)
{
    const int TILE_WIDTH = 48;
    const int TILE_HEIGHT = 72;

    HBRUSH hTileBrush = CreateSolidBrush(RGB(255, 255, 220));
    HBRUSH hShadowBrush = CreateSolidBrush(RGB(180, 180, 180));
    HPEN hBorderPen = CreatePen(PS_SOLID, 2, RGB(80, 80, 80));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hBorderPen);
    
    int offsetX = selected ? -2 : 0;
    int offsetY = selected ? -4 : 0;

    if (isBack)
    {
        HBRUSH hBackBrush = CreateSolidBrush(RGB(40, 100, 40));
        Rectangle(hdc, x + offsetX, y + offsetY, x + TILE_WIDTH + offsetX, y + TILE_HEIGHT + offsetY);
        FillRect(hdc, &RECT{x + 2 + offsetX, y + 2 + offsetY, x + TILE_WIDTH - 2 + offsetX, y + TILE_HEIGHT - 2 + offsetY}, hBackBrush);
        DeleteObject(hBackBrush);
    }
    else
    {
        Rectangle(hdc, x + offsetX, y + offsetY, x + TILE_WIDTH + offsetX, y + TILE_HEIGHT + offsetY);
        FillRect(hdc, &RECT{x + 2 + offsetX, y + 2 + offsetY, x + TILE_WIDTH - 2 + offsetX, y + TILE_HEIGHT - 2 + offsetY}, hTileBrush);

        Tile tile(type);
        TileSuit suit = tile.GetSuit();
        int val = tile.GetNumericValue();

        COLORREF textColor;
        const wchar_t* suitText;
        const wchar_t* numText;

        switch (suit)
        {
        case SUIT_WAN:
            textColor = RGB(200, 0, 0);
            suitText = L"万";
            break;
        case SUIT_TIAO:
            textColor = RGB(0, 150, 0);
            suitText = L"条";
            break;
        case SUIT_TONG:
            textColor = RGB(0, 0, 200);
            suitText = L"筒";
            break;
        default:
            textColor = RGB(0, 0, 0);
            suitText = L"";
        }

        switch (val)
        {
        case 1: numText = L"一"; break;
        case 2: numText = L"二"; break;
        case 3: numText = L"三"; break;
        case 4: numText = L"四"; break;
        case 5: numText = L"五"; break;
        case 6: numText = L"六"; break;
        case 7: numText = L"七"; break;
        case 8: numText = L"八"; break;
        case 9: numText = L"九"; break;
        default: numText = L"";
        }

        SetTextColor(hdc, textColor);
        SetBkMode(hdc, TRANSPARENT);

        HFONT hFont = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"黑体");
        HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

        RECT textRect = { x + 6 + offsetX, y + 10 + offsetY, x + TILE_WIDTH - 6 + offsetX, y + 40 + offsetY };
        DrawText(hdc, numText, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        textRect.top = y + 38 + offsetY;
        textRect.bottom = y + TILE_HEIGHT - 10 + offsetY;
        DrawText(hdc, suitText, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, hOldFont);
        DeleteObject(hFont);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hTileBrush);
    DeleteObject(hShadowBrush);
    DeleteObject(hBorderPen);
}

void DrawGame(HDC hdc)
{
    RECT rect;
    GetClientRect(g_hWndMain, &rect);

    HBRUSH hBgBrush = CreateSolidBrush(g_bgColor);
    FillRect(hdc, &rect, hBgBrush);
    DeleteObject(hBgBrush);

    GamePhase phase = g_game.GetPhase();

    if (phase == PHASE_NOT_STARTED)
    {
        SetTextColor(hdc, RGB(255, 255, 255));
        SetBkMode(hdc, TRANSPARENT);

        HFONT hFont = CreateFont(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"黑体");
        HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

        RECT textRect = rect;
        textRect.top += 200;
        DrawText(hdc, L"二人麻将", -1, &textRect, DT_CENTER | DT_TOP);

        textRect.top += 80;
        HFONT hFont2 = CreateFont(24, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"宋体");
        SelectObject(hdc, hFont2);
        DrawText(hdc, L"请点击菜单：目录 -> 开始", -1, &textRect, DT_CENTER | DT_TOP);

        SelectObject(hdc, hOldFont);
        DeleteObject(hFont);
        DeleteObject(hFont2);
        return;
    }

    const int TILE_WIDTH = 48;
    const int TILE_HEIGHT = 72;
    const int TILE_SPACE = 4;

    const PlayerState& human = g_game.GetHumanState();
    const PlayerState& ai = g_game.GetAIState();
    const std::vector<Tile>& discards = g_game.GetDiscards();

    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkMode(hdc, TRANSPARENT);
    HFONT hStatusFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"宋体");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hStatusFont);

    TextOut(hdc, 20, 20, L"对手 (AI)", 10);
    TextOut(hdc, 20, g_cyClient - 40, L"你的牌", 6);

    wchar_t status[64];
    swprintf_s(status, L"剩余牌数: %d", g_game.GetWallCount());
    TextOut(hdc, g_cxClient - 150, 20, status, (int)wcslen(status));

    if (g_game.GetTurn() == PLAYER_HUMAN && phase == PHASE_DISCARD)
    {
        TextOut(hdc, g_cxClient / 2 - 60, g_cyClient / 2, L"轮到你打牌 (点击牌)", 16);
    }
    else if (g_game.GetTurn() == PLAYER_AI)
    {
        TextOut(hdc, g_cxClient / 2 - 60, g_cyClient / 2, L"对手思考中...", 12);
    }

    SelectObject(hdc, hOldFont);
    DeleteObject(hStatusFont);

    int aiTileCount = (int)ai.hand.size();
    int aiTotalWidth = aiTileCount * (TILE_WIDTH + TILE_SPACE) - TILE_SPACE;
    int aiStartX = (g_cxClient - aiTotalWidth) / 2;
    
    for (int i = 0; i < aiTileCount; ++i)
    {
        DrawTile(hdc, aiStartX + i * (TILE_WIDTH + TILE_SPACE), 50, TILE_WAN1, TRUE, FALSE);
    }

    int aiMeldY = 50 + TILE_HEIGHT + 10;
    int aiMeldX = 20;
    for (const auto& meld : ai.melds)
    {
        for (size_t j = 0; j < meld.size(); ++j)
        {
            DrawTile(hdc, aiMeldX + (int)j * (TILE_WIDTH + TILE_SPACE), aiMeldY, meld[j].type, FALSE, FALSE);
        }
        aiMeldX += (int)meld.size() * (TILE_WIDTH + TILE_SPACE) + 20;
    }

    int humanHandY = g_cyClient - TILE_HEIGHT - 60;
    int humanTileCount = (int)human.hand.size();
    int humanTotalWidth = humanTileCount * (TILE_WIDTH + TILE_SPACE) - TILE_SPACE;
    int humanStartX = (g_cxClient - humanTotalWidth) / 2;
    
    for (int i = 0; i < humanTileCount; ++i)
    {
        BOOL selected = (i == g_selectedTileIndex);
        DrawTile(hdc, humanStartX + i * (TILE_WIDTH + TILE_SPACE), humanHandY, human.hand[i].type, FALSE, selected);
    }

    int humanMeldY = humanHandY - TILE_HEIGHT - 10;
    int humanMeldX = 20;
    for (const auto& meld : human.melds)
    {
        for (size_t j = 0; j < meld.size(); ++j)
        {
            DrawTile(hdc, humanMeldX + (int)j * (TILE_WIDTH + TILE_SPACE), humanMeldY, meld[j].type, FALSE, FALSE);
        }
        humanMeldX += (int)meld.size() * (TILE_WIDTH + TILE_SPACE) + 20;
    }

    int discardStartX = (g_cxClient - 12 * (TILE_WIDTH + TILE_SPACE)) / 2;
    int discardStartY = g_cyClient / 2 - TILE_HEIGHT;
    
    for (size_t i = 0; i < discards.size(); ++i)
    {
        int row = (int)(i / 12);
        int col = (int)(i % 12);
        DrawTile(hdc, discardStartX + col * (TILE_WIDTH + TILE_SPACE), 
            discardStartY + row * (TILE_HEIGHT + TILE_SPACE), 
            discards[i].type, FALSE, FALSE);
    }
}

void HandleTileClick(int x, int y)
{
    if (g_game.GetPhase() != PHASE_DISCARD || g_game.GetTurn() != PLAYER_HUMAN)
        return;

    const int TILE_WIDTH = 48;
    const int TILE_HEIGHT = 72;
    const int TILE_SPACE = 4;

    const PlayerState& human = g_game.GetHumanState();
    int humanTileCount = (int)human.hand.size();
    int humanTotalWidth = humanTileCount * (TILE_WIDTH + TILE_SPACE) - TILE_SPACE;
    int humanStartX = (g_cxClient - humanTotalWidth) / 2;
    int humanHandY = g_cyClient - TILE_HEIGHT - 60;

    int oldSelected = g_selectedTileIndex;
    g_selectedTileIndex = -1;

    for (int i = 0; i < humanTileCount; ++i)
    {
        int tileX = humanStartX + i * (TILE_WIDTH + TILE_SPACE);
        int tileY = humanHandY;
        
        if (oldSelected == i)
        {
            tileY -= 4;
        }

        if (x >= tileX && x < tileX + TILE_WIDTH &&
            y >= tileY && y < tileY + TILE_HEIGHT)
        {
            if (oldSelected == i)
            {
                PlayerDiscard(i);
                g_selectedTileIndex = -1;
            }
            else
            {
                g_selectedTileIndex = i;
            }
            InvalidateRect(g_hWndMain, nullptr, FALSE);
            return;
        }
    }

    g_selectedTileIndex = -1;
    InvalidateRect(g_hWndMain, nullptr, FALSE);
}

void PlayerDiscard(int index)
{
    if (index < 0 || index >= (int)g_game.GetHumanState().hand.size())
        return;

    Tile discarded = g_game.GetHumanState().hand[index];
    g_game.GetHumanState().hand.erase(g_game.GetHumanState().hand.begin() + index);
    g_game.AddDiscard(discarded);

    g_game.SetPhase(PHASE_OPERATION);
    g_game.SetPendingDiscard(discarded.type);

    InvalidateRect(g_hWndMain, nullptr, FALSE);
    UpdateWindow(g_hWndMain);

    OperationType opType;
    if (g_game.AIThinkForOperation(discarded.type, opType))
    {
        if (opType == OP_HU)
        {
            MessageBox(g_hWndMain, L"对手胡了！你输了！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
            g_game.SetPhase(PHASE_GAME_OVER);
            CheckGameEnd();
            return;
        }
        else if (opType == OP_KONG)
        {
            g_game.DoKong(g_game.GetAIState(), discarded.type);
            if (!g_game.GetDiscards().empty())
            {
                g_game.GetDiscards().pop_back();
            }
            
            Tile newTile = g_game.DrawTile();
            if (newTile.type != TILE_COUNT)
            {
                g_game.GetAIState().hand.push_back(newTile);
                g_game.GetAIState().SortHand();
            }
        }
        else if (opType == OP_PUNG)
        {
            g_game.DoPung(g_game.GetAIState(), discarded.type);
            if (!g_game.GetDiscards().empty())
            {
                g_game.GetDiscards().pop_back();
            }
        }
        
        InvalidateRect(g_hWndMain, nullptr, FALSE);
        UpdateWindow(g_hWndMain);
    }

    g_game.SetTurn(PLAYER_AI);
    g_game.SetPhase(PHASE_DRAW);
    InvalidateRect(g_hWndMain, nullptr, FALSE);
    UpdateWindow(g_hWndMain);

    SetTimer(g_hWndMain, 1, 800, nullptr);
}

void AITurn()
{
    GamePhase phase = g_game.GetPhase();
    
    if (phase == PHASE_DRAW && g_game.GetTurn() == PLAYER_AI)
    {
        if (g_game.GetWallCount() > 0)
        {
            Tile tile = g_game.DrawTile();
            if (tile.type != TILE_COUNT)
            {
                g_game.GetAIState().hand.push_back(tile);
                g_game.GetAIState().SortHand();
                
                if (g_game.CheckHu(g_game.GetAIState().hand))
                {
                    MessageBox(g_hWndMain, L"对手自摸！你输了！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                    g_game.SetPhase(PHASE_GAME_OVER);
                    CheckGameEnd();
                    return;
                }
            }
        }
        else
        {
            MessageBox(g_hWndMain, L"牌堆已空，平局！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
            g_game.SetPhase(PHASE_GAME_OVER);
            CheckGameEnd();
            return;
        }

        g_game.SetPhase(PHASE_DISCARD);
        InvalidateRect(g_hWndMain, nullptr, FALSE);
        UpdateWindow(g_hWndMain);
        SetTimer(g_hWndMain, 1, 800, nullptr);
    }
    else if (phase == PHASE_DISCARD && g_game.GetTurn() == PLAYER_AI)
    {
        int discardIdx = g_game.GetAITileToDiscard();
        if (discardIdx >= 0 && discardIdx < (int)g_game.GetAIState().hand.size())
        {
            Tile discarded = g_game.GetAIState().hand[discardIdx];
            g_game.GetAIState().hand.erase(g_game.GetAIState().hand.begin() + discardIdx);
            g_game.AddDiscard(discarded);

            InvalidateRect(g_hWndMain, nullptr, FALSE);
            UpdateWindow(g_hWndMain);

            g_game.SetPhase(PHASE_OPERATION);
            g_game.SetPendingDiscard(discarded.type);

            std::vector<Tile> testHand = g_game.GetHumanState().hand;
            testHand.push_back(Tile(discarded.type));
            if (g_game.CheckHu(testHand))
            {
                g_game.SetPhase(PHASE_GAME_OVER);
                MessageBox(g_hWndMain, L"恭喜！你胡了！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                CheckGameEnd();
                return;
            }
            
            int chowType = 0;
            BOOL canChow = g_game.CheckChow(discarded.type, g_game.GetHumanState(), chowType);
            BOOL canKong = g_game.CheckKong(discarded.type, g_game.GetHumanState());
            BOOL canPung = g_game.CheckPung(discarded.type, g_game.GetHumanState());
            
            if (canKong)
            {
                if (MessageBox(g_hWndMain, L"是否杠牌？", L"操作选择", MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    g_game.DoKong(g_game.GetHumanState(), discarded.type);
                    if (!g_game.GetDiscards().empty())
                    {
                        g_game.GetDiscards().pop_back();
                    }
                    
                    if (g_game.GetWallCount() > 0)
                    {
                        Tile newTile = g_game.DrawTile();
                        if (newTile.type != TILE_COUNT)
                        {
                            g_game.GetHumanState().hand.push_back(newTile);
                            g_game.GetHumanState().SortHand();
                            
                            if (g_game.CheckHu(g_game.GetHumanState().hand))
                            {
                                g_game.SetPhase(PHASE_GAME_OVER);
                                MessageBox(g_hWndMain, L"恭喜！杠上开花！你赢了！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                                CheckGameEnd();
                                return;
                            }
                        }
                    }
                    
                    g_game.SetPhase(PHASE_DISCARD);
                    g_game.SetTurn(PLAYER_HUMAN);
                    InvalidateRect(g_hWndMain, nullptr, FALSE);
                    return;
                }
            }
            
            if (canPung)
            {
                if (MessageBox(g_hWndMain, L"是否碰牌？", L"操作选择", MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    g_game.DoPung(g_game.GetHumanState(), discarded.type);
                    if (!g_game.GetDiscards().empty())
                    {
                        g_game.GetDiscards().pop_back();
                    }
                    
                    g_game.SetPhase(PHASE_DISCARD);
                    g_game.SetTurn(PLAYER_HUMAN);
                    InvalidateRect(g_hWndMain, nullptr, FALSE);
                    return;
                }
            }
            
            if (canChow)
            {
                const wchar_t* chowDesc = L"";
                Tile t(discarded.type);
                int val = t.GetNumericValue();
                const wchar_t* suitName = L"";
                switch (t.GetSuit())
                {
                case SUIT_WAN: suitName = L"万"; break;
                case SUIT_TIAO: suitName = L"条"; break;
                case SUIT_TONG: suitName = L"筒"; break;
                }
                
                wchar_t chowText[128];
                if (chowType == 1)
                {
                    swprintf_s(chowText, L"是否吃牌？（%d%s、%d%s、%d%s）", 
                        val - 2, suitName, val - 1, suitName, val, suitName);
                }
                else if (chowType == 2)
                {
                    swprintf_s(chowText, L"是否吃牌？（%d%s、%d%s、%d%s）", 
                        val - 1, suitName, val, suitName, val + 1, suitName);
                }
                else
                {
                    swprintf_s(chowText, L"是否吃牌？（%d%s、%d%s、%d%s）", 
                        val, suitName, val + 1, suitName, val + 2, suitName);
                }
                
                if (MessageBox(g_hWndMain, chowText, L"操作选择", MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    g_game.DoChow(g_game.GetHumanState(), discarded.type, chowType);
                    if (!g_game.GetDiscards().empty())
                    {
                        g_game.GetDiscards().pop_back();
                    }
                    
                    g_game.SetPhase(PHASE_DISCARD);
                    g_game.SetTurn(PLAYER_HUMAN);
                    InvalidateRect(g_hWndMain, nullptr, FALSE);
                    return;
                }
            }

            if (g_game.GetWallCount() > 0)
            {
                Tile tile = g_game.DrawTile();
                if (tile.type != TILE_COUNT)
                {
                    g_game.GetHumanState().hand.push_back(tile);
                    g_game.GetHumanState().SortHand();
                    
                    if (g_game.CheckHu(g_game.GetHumanState().hand))
                    {
                        g_game.SetPhase(PHASE_GAME_OVER);
                        MessageBox(g_hWndMain, L"恭喜！自摸！你赢了！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                        CheckGameEnd();
                        return;
                    }
                }
            }
            else
            {
                MessageBox(g_hWndMain, L"牌堆已空，平局！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                g_game.SetPhase(PHASE_GAME_OVER);
                CheckGameEnd();
                return;
            }

            g_game.SetPhase(PHASE_DISCARD);
            g_game.SetTurn(PLAYER_HUMAN);
            InvalidateRect(g_hWndMain, nullptr, FALSE);
        }
    }
}

void CheckGameEnd()
{
    if (g_game.GetPhase() == PHASE_GAME_OVER)
    {
        g_game.Reset();
        InvalidateRect(g_hWndMain, nullptr, FALSE);
    }
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        g_hWndMain = hWnd;
        InitOffscreenBuffer(hWnd);
        break;

    case WM_SIZE:
        InitOffscreenBuffer(hWnd);
        break;

    case WM_TIMER:
        if (wParam == 1)
        {
            KillTimer(hWnd, 1);
            AITurn();
        }
        break;

    case WM_LBUTTONDOWN:
        {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            HandleTileClick(x, y);
        }
        break;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);

            if (g_hOffscreenDC && g_hOffscreenBitmap)
            {
                DrawGame(g_hOffscreenDC);
                BitBlt(hdc, 0, 0, g_cxClient, g_cyClient, g_hOffscreenDC, 0, 0, SRCCOPY);
            }
            else
            {
                DrawGame(hdc);
            }

            EndPaint(hWnd, &ps);
        }
        break;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case IDM_MENU_START:
                g_selectedTileIndex = -1;
                g_game.StartGame();
                
                if (g_game.GetHumanState().hand.size() == 14 && g_game.CheckHu(g_game.GetHumanState().hand))
                {
                    MessageBox(hWnd, L"恭喜！天胡！你赢了！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                    g_game.SetPhase(PHASE_GAME_OVER);
                    CheckGameEnd();
                }
                else
                {
                    Tile tile = g_game.DrawTile();
                    if (tile.type != TILE_COUNT)
                    {
                        g_game.GetHumanState().hand.push_back(tile);
                        g_game.GetHumanState().SortHand();
                        g_game.SetPhase(PHASE_DISCARD);
                        
                        if (g_game.CheckHu(g_game.GetHumanState().hand))
                        {
                            g_game.SetPhase(PHASE_GAME_OVER);
                            MessageBox(hWnd, L"恭喜！你赢了！", L"游戏结束", MB_OK | MB_ICONINFORMATION);
                            CheckGameEnd();
                        }
                    }
                }
                InvalidateRect(hWnd, nullptr, FALSE);
                break;

            case IDM_MENU_CONFIG:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, ConfigDlgProc);
                break;

            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;

            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;

            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;

    case WM_DESTROY:
        CleanupOffscreenBuffer();
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK ConfigDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        {
            SetWindowText(hDlg, L"配置 - 背景颜色");
            SetDlgItemText(hDlg, IDOK, L"选择颜色");
            SetDlgItemText(hDlg, IDCANCEL, L"关闭");
            
            RECT rc;
            GetWindowRect(hDlg, &rc);
            SetWindowPos(hDlg, nullptr, 0, 0, 220, 100, SWP_NOMOVE | SWP_NOZORDER);
        }
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            if (wmId == IDOK)
            {
                COLORREF acrCustClr[16] = {0};
                CHOOSECOLOR cc;
                ZeroMemory(&cc, sizeof(cc));
                cc.lStructSize = sizeof(cc);
                cc.hwndOwner = hDlg;
                cc.lpCustColors = (LPDWORD)acrCustClr;
                cc.rgbResult = g_bgColor;
                cc.Flags = CC_FULLOPEN | CC_RGBINIT;

                if (ChooseColor(&cc))
                {
                    g_bgColor = cc.rgbResult;
                    InvalidateRect(g_hWndMain, nullptr, FALSE);
                }
            }
            else if (wmId == IDCANCEL)
            {
                EndDialog(hDlg, LOWORD(wParam));
                return (INT_PTR)TRUE;
            }
        }
        break;
    }
    return (INT_PTR)FALSE;
}
