///////////////////////////////////////////////////////////////
// Phrase.cpp
// класс, описывающий фразу (элемент диалога)
///////////////////////////////////////////////////////////////

// #include "StdAfx.h"
#include "StdAfx_g.h"
#include "Phrase.h"

#include "xrGameAI/Core/ai_space.h"
#include "GameObject.h"
// #include "script_game_object.h"
#include "../xrGame/script_game_object.h"

LPCSTR CPhrase::GetText() const { return m_text.c_str(); }
LPCSTR CPhrase::GetScriptText() const { return m_script_text_val.c_str(); }
bool CPhrase::IsDummy() const
{
    //	if( (xr_strlen(GetText()) == 0) && (xr_strlen( GetScriptText() ) == 0) )
    if ((m_text.size() == 0) && (m_script_text_val.size() == 0) && (m_script_text_id.size() == 0))
    {
        return true;
    }

    return false;
}
