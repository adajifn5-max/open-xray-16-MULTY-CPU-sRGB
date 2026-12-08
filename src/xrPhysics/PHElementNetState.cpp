// #include "StdAfx.h"
#include "StdAfx_p1.h"
#include "PhysicsShell.h"
#include "PHInterpolation.h"
#include "PHElement.h"
#include "PHObject.h"
#include "PHWorld.h"
#include "PHShell.h"

void CPHElement::get_State(SPHNetState& state)
{
    GetGlobalPositionDynamic(&state.position);
    getQuaternion(state.quaternion);
    m_body_interpolation.GetPosition(state.previous_position, 0);
    m_body_interpolation.GetRotation(state.previous_quaternion, 0);
    get_LinearVel(state.linear_vel);
    get_AngularVel(state.angular_vel);
    getForce(state.force);
    getTorque(state.torque);
    if (!isActive())
    {
        state.enabled = false;
        return;
    }
    state.enabled = !!dBodyIsEnabled(m_body);
}
void CPHElement::set_State(const SPHNetState& state)
{
    // bUpdate=true;
    m_flags.set(flUpdate, TRUE);
    SetGlobalPositionDynamic(state.position);
    setQuaternion(state.quaternion);
    m_body_interpolation.SetPosition(state.previous_position, 0);
    m_body_interpolation.SetRotation(state.previous_quaternion, 0);
    m_body_interpolation.SetPosition(state.position, 1);
    m_body_interpolation.SetRotation(state.quaternion, 1);
    set_LinearVel(state.linear_vel);
    set_AngularVel(state.angular_vel);
    setForce(state.force);
    setTorque(state.torque);
    if (!isActive())
        return;
#if 1
    // if (state.enabled && !dBodyIsEnabled(m_body))
    if (state.enabled)
    {
        if (!dBodyIsEnabled(m_body))
            dBodyEnable(m_body);
        if (!m_shell->is_active())
            m_shell->EnableObject(0);
    }
    // if (!state.enabled && dBodyIsEnabled(m_body))
    else
    {
        // m_shell->DisableObject();
        Disable();
        bool anyEnabled = false;
        for (auto* element : m_shell->Elements())
        {
            if (element->isEnabled())
            {
                anyEnabled = true;
                break;
            }
        }
        if (!anyEnabled && m_shell->is_active())
            m_shell->DisableObject();
    }
#endif
    CPHDisablingFull::Reinit();
    m_flags.set(flUpdate, TRUE);
}

void CPHElement::net_Export(NET_Packet& P)
{
    SPHNetState state;
    get_State(state);
    state.net_Export(P);
}

void CPHElement::net_Import(NET_Packet& P)
{
    SPHNetState state;
    state.net_Import(P);
    set_State(state);
}
