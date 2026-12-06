// CDemoPlay.h: interface for the CDemoPlay class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_FDEMOPLAY_H__9B07E6E0_FC3C_11D3_B4E3_4854E82A090D__INCLUDED_)
#define AFX_FDEMOPLAY_H__9B07E6E0_FC3C_11D3_B4E3_4854E82A090D__INCLUDED_
#include "Effector.h"

// refs
class COMotion;
struct SAnimParams;

// class
class ENGINE_API CDemoPlay : public CEffectorCam
{
    // 2.12.7 - previous implementation:
    // COMotion* m_pMotion;
    COMotion* m_pMotion{};
    // 2.12.7 - previous implementation:
    // SAnimParams* m_MParam;
    SAnimParams* m_MParam{};

    xr_vector<Fmatrix> seq;
    // 2.12.7 - previous implementation:
    // int m_count;
    int m_count{};
    // 2.12.7 - previous implementation:
    // float fStartTime;
    float fStartTime{};
    // 2.12.7 - previous implementation:
    // float fSpeed;
    float fSpeed{};
    // 2.12.7 - previous implementation:
    // u32 dwCyclesLeft;
    u32 dwCyclesLeft{};

    // statistics
    // 2.12.7 - previous implementation:
    // bool stat_started;
    bool stat_started{};
    CTimer stat_Timer_frame;
    CTimer stat_Timer_total;
    // 2.12.7 - previous implementation:
    // u32 stat_StartFrame;
    u32 stat_StartFrame{};
    xr_vector<float> stat_table;

    void stat_Start();
    void stat_Stop();

public:
    virtual bool ProcessCam(SCamEffectorInfo& info);

    CDemoPlay(const char* name, float ms, u32 cycles, float life_time = 60 * 60 * 1000);
    virtual ~CDemoPlay();
};

#endif // !defined(AFX_FDEMOPLAY_H__9B07E6E0_FC3C_11D3_B4E3_4854E82A090D__INCLUDED_)
