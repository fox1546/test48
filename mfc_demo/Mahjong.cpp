#include "Mahjong.h"

MahjongGame::MahjongGame()
    : m_phase(PHASE_NOT_STARTED)
    , m_turn(PLAYER_HUMAN)
    , m_pendingDiscard(TILE_COUNT)
{
}

MahjongGame::~MahjongGame()
{
}

void MahjongGame::Reset()
{
    m_wall.clear();
    m_human.hand.clear();
    m_human.melds.clear();
    m_ai.hand.clear();
    m_ai.melds.clear();
    m_discards.clear();
    m_phase = PHASE_NOT_STARTED;
    m_turn = PLAYER_HUMAN;
    m_pendingDiscard = TILE_COUNT;
}

void MahjongGame::StartGame()
{
    Reset();
    ShuffleTiles();
    DealTiles();
    m_phase = PHASE_DRAW;
    m_turn = PLAYER_HUMAN;
}

void MahjongGame::ShuffleTiles()
{
    m_wall.clear();
    
    for (int i = 0; i < TILE_COUNT; ++i)
    {
        for (int j = 0; j < 4; ++j)
        {
            m_wall.push_back(Tile((TileType)i));
        }
    }
    
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(m_wall.begin(), m_wall.end(), g);
}

void MahjongGame::DealTiles()
{
    for (int i = 0; i < 13; ++i)
    {
        if (!m_wall.empty())
        {
            m_human.hand.push_back(m_wall.back());
            m_wall.pop_back();
        }
        if (!m_wall.empty())
        {
            m_ai.hand.push_back(m_wall.back());
            m_wall.pop_back();
        }
    }
    
    m_human.SortHand();
    m_ai.SortHand();
}

Tile MahjongGame::DrawTile()
{
    if (!m_wall.empty())
    {
        Tile tile = m_wall.back();
        m_wall.pop_back();
        return tile;
    }
    return Tile();
}

Tile MahjongGame::GetLastDiscard() const
{
    if (!m_discards.empty())
    {
        return m_discards.back();
    }
    return Tile();
}

int MahjongGame::CountTilesOfType(TileType type, const std::vector<Tile>& tiles)
{
    int count = 0;
    for (const Tile& t : tiles)
    {
        if (t.type == type) count++;
    }
    return count;
}

bool MahjongGame::CheckPung(TileType tile, const PlayerState& player)
{
    int count = 0;
    for (const Tile& t : player.hand)
    {
        if (t.type == tile) count++;
    }
    return count >= 2;
}

bool MahjongGame::CheckKong(TileType tile, const PlayerState& player)
{
    int count = 0;
    for (const Tile& t : player.hand)
    {
        if (t.type == tile) count++;
    }
    return count >= 3;
}

bool MahjongGame::CheckChow(TileType tile, const PlayerState& player, int& chowType)
{
    chowType = 0;
    
    Tile discardTile(tile);
    TileSuit suit = discardTile.GetSuit();
    int val = discardTile.GetNumericValue();
    
    bool hasPrev1 = false, hasPrev2 = false;
    bool hasNext1 = false, hasNext2 = false;
    
    for (const Tile& t : player.hand)
    {
        if (t.GetSuit() != suit) continue;
        
        int tVal = t.GetNumericValue();
        if (tVal == val - 1) hasPrev1 = true;
        if (tVal == val - 2) hasPrev2 = true;
        if (tVal == val + 1) hasNext1 = true;
        if (tVal == val + 2) hasNext2 = true;
    }
    
    bool canChow = false;
    
    if (val >= 3 && hasPrev1 && hasPrev2)
    {
        chowType = 1;
        canChow = true;
    }
    else if (val >= 2 && val <= 8 && hasPrev1 && hasNext1)
    {
        chowType = 2;
        canChow = true;
    }
    else if (val <= 7 && hasNext1 && hasNext2)
    {
        chowType = 3;
        canChow = true;
    }
    
    return canChow;
}

bool MahjongGame::IsTriplet(TileType t1, TileType t2, TileType t3)
{
    return (t1 == t2) && (t2 == t3);
}

bool MahjongGame::IsSequence(TileType t1, TileType t2, TileType t3)
{
    Tile tile1(t1), tile2(t2), tile3(t3);
    
    if (tile1.GetSuit() != tile2.GetSuit() || tile2.GetSuit() != tile3.GetSuit())
        return false;
    
    int v1 = tile1.GetNumericValue();
    int v2 = tile2.GetNumericValue();
    int v3 = tile3.GetNumericValue();
    
    return (v2 == v1 + 1 && v3 == v2 + 1);
}

bool MahjongGame::CheckHu(const std::vector<Tile>& hand)
{
    if (hand.size() != 14) return false;
    
    std::vector<Tile> sorted = hand;
    std::sort(sorted.begin(), sorted.end());
    
    for (int i = 0; i < (int)sorted.size(); i++)
    {
        if (i > 0 && sorted[i].type == sorted[i-1].type) continue;
        
        if (i + 1 < (int)sorted.size() && sorted[i].type == sorted[i+1].type)
        {
            std::vector<Tile> testHand = sorted;
            testHand.erase(testHand.begin() + i, testHand.begin() + i + 2);
            
            if (CheckMelds(testHand))
            {
                return true;
            }
        }
    }
    
    return false;
}

bool MahjongGame::CheckMelds(std::vector<Tile>& sortedTiles)
{
    if (sortedTiles.empty()) return true;
    
    TileType firstType = sortedTiles[0].type;
    int count = 0;
    for (const Tile& t : sortedTiles)
    {
        if (t.type == firstType) count++;
    }
    
    if (count >= 3)
    {
        std::vector<Tile> test = sortedTiles;
        int removed = 0;
        for (auto it = test.begin(); it != test.end() && removed < 3; )
        {
            if (it->type == firstType)
            {
                it = test.erase(it);
                removed++;
            }
            else
            {
                ++it;
            }
        }
        if (CheckMelds(test)) return true;
    }
    
    TileSuit suit = sortedTiles[0].GetSuit();
    int val = sortedTiles[0].GetNumericValue();
    
    if (val + 2 <= 9)
    {
        TileType t1 = (TileType)((int)firstType + 1);
        TileType t2 = (TileType)((int)firstType + 2);
        
        bool hasT1 = false, hasT2 = false;
        for (const Tile& t : sortedTiles)
        {
            if (t.type == t1) hasT1 = true;
            if (t.type == t2) hasT2 = true;
        }
        
        if (hasT1 && hasT2)
        {
            std::vector<Tile> test = sortedTiles;
            bool removed0 = false, removed1 = false, removed2 = false;
            
            for (auto it = test.begin(); it != test.end(); )
            {
                if (!removed0 && it->type == firstType)
                {
                    it = test.erase(it);
                    removed0 = true;
                }
                else if (!removed1 && it->type == t1)
                {
                    it = test.erase(it);
                    removed1 = true;
                }
                else if (!removed2 && it->type == t2)
                {
                    it = test.erase(it);
                    removed2 = true;
                }
                else
                {
                    ++it;
                }
            }
            
            if (CheckMelds(test)) return true;
        }
    }
    
    return false;
}

void MahjongGame::DoPung(PlayerState& player, TileType tile)
{
    std::vector<Tile> meld;
    meld.push_back(Tile(tile));
    meld.push_back(Tile(tile));
    meld.push_back(Tile(tile));
    
    int removed = 0;
    for (auto it = player.hand.begin(); it != player.hand.end() && removed < 2; )
    {
        if (it->type == tile)
        {
            it = player.hand.erase(it);
            removed++;
        }
        else
        {
            ++it;
        }
    }
    
    player.melds.push_back(meld);
}

void MahjongGame::DoKong(PlayerState& player, TileType tile)
{
    std::vector<Tile> meld;
    meld.push_back(Tile(tile));
    meld.push_back(Tile(tile));
    meld.push_back(Tile(tile));
    meld.push_back(Tile(tile));
    
    int removed = 0;
    for (auto it = player.hand.begin(); it != player.hand.end() && removed < 3; )
    {
        if (it->type == tile)
        {
            it = player.hand.erase(it);
            removed++;
        }
        else
        {
            ++it;
        }
    }
    
    player.melds.push_back(meld);
}

void MahjongGame::DoChow(PlayerState& player, TileType tile, int chowType)
{
    std::vector<Tile> meld;
    Tile discardTile(tile);
    TileSuit suit = discardTile.GetSuit();
    int val = discardTile.GetNumericValue();
    
    TileType t1, t2, t3;
    
    if (chowType == 1)
    {
        t1 = (TileType)((int)tile - 2);
        t2 = (TileType)((int)tile - 1);
        t3 = tile;
    }
    else if (chowType == 2)
    {
        t1 = (TileType)((int)tile - 1);
        t2 = tile;
        t3 = (TileType)((int)tile + 1);
    }
    else
    {
        t1 = tile;
        t2 = (TileType)((int)tile + 1);
        t3 = (TileType)((int)tile + 2);
    }
    
    meld.push_back(Tile(t1));
    meld.push_back(Tile(t2));
    meld.push_back(Tile(t3));
    
    bool removedT1 = false, removedT2 = false;
    
    for (auto it = player.hand.begin(); it != player.hand.end(); )
    {
        if (!removedT1 && it->type == t1)
        {
            it = player.hand.erase(it);
            removedT1 = true;
        }
        else if (!removedT2 && it->type == t2)
        {
            it = player.hand.erase(it);
            removedT2 = true;
        }
        else if (it->type == t3)
        {
            it = player.hand.erase(it);
        }
        else
        {
            ++it;
        }
    }
    
    player.melds.push_back(meld);
}

int MahjongGame::GetAITileToDiscard()
{
    if (m_ai.hand.empty()) return -1;
    
    std::vector<Tile> sorted = m_ai.hand;
    std::sort(sorted.begin(), sorted.end());
    
    std::vector<int> score((int)m_ai.hand.size(), 0);
    
    for (int i = 0; i < (int)sorted.size(); ++i)
    {
        int sameCount = 0;
        int seqCount = 0;
        
        for (int j = 0; j < (int)sorted.size(); ++j)
        {
            if (i == j) continue;
            
            if (sorted[j].type == sorted[i].type)
            {
                sameCount++;
            }
            
            if (sorted[j].GetSuit() == sorted[i].GetSuit())
            {
                int diff = abs(sorted[j].GetNumericValue() - sorted[i].GetNumericValue());
                if (diff == 1 || diff == 2)
                {
                    seqCount++;
                }
            }
        }
        
        score[i] = sameCount * 10 + seqCount * 5;
    }
    
    int minScore = score[0];
    int minIdx = 0;
    
    for (int i = 1; i < (int)score.size(); ++i)
    {
        if (score[i] < minScore)
        {
            minScore = score[i];
            minIdx = i;
        }
    }
    
    TileType discardType = sorted[minIdx].type;
    
    for (int i = 0; i < (int)m_ai.hand.size(); ++i)
    {
        if (m_ai.hand[i].type == discardType)
        {
            return i;
        }
    }
    
    return 0;
}

bool MahjongGame::AIThinkForOperation(TileType discardTile, OperationType& opType)
{
    opType = OP_NONE;
    
    if (CheckKong(discardTile, m_ai))
    {
        opType = OP_KONG;
        return true;
    }
    
    if (CheckPung(discardTile, m_ai))
    {
        opType = OP_PUNG;
        return true;
    }
    
    std::vector<Tile> testHand = m_ai.hand;
    testHand.push_back(Tile(discardTile));
    if (CheckHu(testHand))
    {
        opType = OP_HU;
        return true;
    }
    
    return false;
}
