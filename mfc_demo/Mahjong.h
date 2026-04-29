#pragma once

#include "framework.h"
#include <vector>
#include <algorithm>
#include <random>

enum TileType
{
    TILE_WAN1 = 0,    // 一万
    TILE_WAN2,         // 二万
    TILE_WAN3,
    TILE_WAN4,
    TILE_WAN5,
    TILE_WAN6,
    TILE_WAN7,
    TILE_WAN8,
    TILE_WAN9,
    TILE_TIAO1,        // 一条
    TILE_TIAO2,
    TILE_TIAO3,
    TILE_TIAO4,
    TILE_TIAO5,
    TILE_TIAO6,
    TILE_TIAO7,
    TILE_TIAO8,
    TILE_TIAO9,
    TILE_TONG1,        // 一筒
    TILE_TONG2,
    TILE_TONG3,
    TILE_TONG4,
    TILE_TONG5,
    TILE_TONG6,
    TILE_TONG7,
    TILE_TONG8,
    TILE_TONG9,
    TILE_COUNT
};

enum TileSuit
{
    SUIT_WAN,    // 万
    SUIT_TIAO,   // 条
    SUIT_TONG,   // 筒
    SUIT_COUNT
};

enum GamePhase
{
    PHASE_NOT_STARTED,
    PHASE_DRAW,
    PHASE_DISCARD,
    PHASE_OPERATION,
    PHASE_GAME_OVER
};

enum PlayerTurn
{
    PLAYER_HUMAN,
    PLAYER_AI
};

enum OperationType
{
    OP_NONE = 0,
    OP_CHOW,    // 吃
    OP_PUNG,    // 碰
    OP_KONG,    // 杠
    OP_HU       // 胡
};

struct Tile
{
    TileType type;
    bool isUsed;
    int value;
    
    Tile() : type(TILE_COUNT), isUsed(false), value(0) {}
    Tile(TileType t) : type(t), isUsed(false)
    {
        value = GetNumericValue();
    }
    
    TileSuit GetSuit() const
    {
        if (type < TILE_TIAO1) return SUIT_WAN;
        if (type < TILE_TONG1) return SUIT_TIAO;
        return SUIT_TONG;
    }
    
    int GetNumericValue() const
    {
        if (type < TILE_TIAO1) return (int)type - (int)TILE_WAN1 + 1;
        if (type < TILE_TONG1) return (int)type - (int)TILE_TIAO1 + 1;
        return (int)type - (int)TILE_TONG1 + 1;
    }
    
    bool operator<(const Tile& other) const
    {
        return type < other.type;
    }
    
    bool operator==(const Tile& other) const
    {
        return type == other.type;
    }
};

struct PlayerState
{
    std::vector<Tile> hand;
    std::vector<std::vector<Tile>> melds;
    
    void SortHand()
    {
        std::sort(hand.begin(), hand.end());
    }
    
    int GetHandCount() const
    {
        return (int)hand.size();
    }
    
    void RemoveTile(TileType type)
    {
        for (auto it = hand.begin(); it != hand.end(); ++it)
        {
            if (it->type == type)
            {
                hand.erase(it);
                break;
            }
        }
    }
};

class MahjongGame
{
public:
    MahjongGame();
    ~MahjongGame();
    
    void Reset();
    void StartGame();
    void ShuffleTiles();
    void DealTiles();
    Tile DrawTile();
    
    bool CheckPung(TileType tile, const PlayerState& player);
    bool CheckKong(TileType tile, const PlayerState& player);
    bool CheckChow(TileType tile, const PlayerState& player, int& chowType);
    bool CheckHu(const std::vector<Tile>& hand);
    bool CheckWaitingHu(const std::vector<Tile>& hand);
    int CountTilesOfType(TileType type, const std::vector<Tile>& tiles);
    
    void DoPung(PlayerState& player, TileType tile);
    void DoKong(PlayerState& player, TileType tile);
    void DoChow(PlayerState& player, TileType tile, int chowType);
    
    GamePhase GetPhase() const { return m_phase; }
    PlayerTurn GetTurn() const { return m_turn; }
    int GetWallCount() const { return (int)m_wall.size(); }
    const PlayerState& GetHumanState() const { return m_human; }
    const PlayerState& GetAIState() const { return m_ai; }
    const std::vector<Tile>& GetDiscards() const { return m_discards; }
    Tile GetLastDiscard() const;
    
    void SetPhase(GamePhase phase) { m_phase = phase; }
    void SetTurn(PlayerTurn turn) { m_turn = turn; }
    PlayerState& GetHumanState() { return m_human; }
    PlayerState& GetAIState() { return m_ai; }
    std::vector<Tile>& GetDiscards() { return m_discards; }
    void AddDiscard(const Tile& tile) { m_discards.push_back(tile); }
    TileType GetPendingDiscard() const { return m_pendingDiscard; }
    void SetPendingDiscard(TileType type) { m_pendingDiscard = type; }
    
    int GetAITileToDiscard();
    bool AIThinkForOperation(TileType discardTile, OperationType& opType);
    
private:
    std::vector<Tile> m_wall;
    PlayerState m_human;
    PlayerState m_ai;
    std::vector<Tile> m_discards;
    GamePhase m_phase;
    PlayerTurn m_turn;
    TileType m_pendingDiscard;
    
    bool CheckPairs(std::vector<Tile>& sortedTiles);
    bool CheckMelds(std::vector<Tile>& sortedTiles);
    bool IsSequence(TileType t1, TileType t2, TileType t3);
    bool IsTriplet(TileType t1, TileType t2, TileType t3);
};
