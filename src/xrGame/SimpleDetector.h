#pragma once
#include "CustomDetector.h"

class CUIArtefactDetectorSimple;

class CSimpleDetector : public CCustomDetector
{
    typedef CCustomDetector inherited;

public:
    CSimpleDetector();
    void on_b_hud_detach() override;
protected:
    void Scan() override;
    void CreateUI() override;
    CUIArtefactDetectorSimple& ui() const;
};
