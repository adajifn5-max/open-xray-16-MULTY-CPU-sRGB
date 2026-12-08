// #include "StdAfx.h"
#include "StdAfx_p1.h"

#include "PHCommander.h"
#include "PHSimpleCalls.h"

#ifdef DEBUG
//#include "PHWorld.h"
#endif

CPHCall::CPHCall(CPHCondition* condition, CPHAction* action)
{
    m_action = action;
    m_condition = condition;
}

CPHCall::~CPHCall()
{
    xr_delete(m_action);
    xr_delete(m_condition);
}

// Crashes in this file appeared after we removed memory pools
// XXX: Recheck if there's memory problems with CPHCommander and CPHCall that were hidden in the original engine
// XXX: Check if checking m_action and m_condition for nullptr is correct and only way to fix crashes

bool CPHCall::obsolete()
{
        // return m_action->obsolete() ||
    //        m_condition->obsolete();

    return m_cancelled ||
        m_action->obsolete() ||
        m_condition->obsolete();
}

void CPHCall::check()
{
       // if (m_condition->is_true())
    //     m_action->run();

    if (!m_cancelled &&
        m_condition->is_true() &&
        !m_cancelled)
    {
        m_action->run();
    }
}

bool CPHCall::equal(CPHReqComparerV* cmp_condition, CPHReqComparerV* cmp_action)
{
        // return m_action->compare(cmp_action) &&
    //        m_condition->compare(cmp_condition);

    return !m_cancelled &&
        m_action->compare(cmp_action) &&
        m_condition->compare(cmp_condition);
}

bool CPHCall::is_any(CPHReqComparerV* v)
{
        // return m_action->compare(v) || m_condition->compare(v);

    return !m_cancelled &&
        (m_action->compare(v) || m_condition->compare(v));
}

void delete_call(CPHCall*& call)
{
    try
    {
        xr_delete(call);
    }
    catch (...)
    {
        call = nullptr;
    }
}
/////////////////////////////////////////////////////////////////////////////////
CPHCommander::~CPHCommander() { clear(); }

void CPHCommander::clear()
{
        if (m_updating)
    {
        for (auto* call : m_calls)
            call->cancel();

        for (const auto& entry : m_callsUpdateDeferred)
        {
            if (entry.second)
                entry.first->cancel();
        }

        return;
    }
    for (auto& it : m_calls)
        delete_call(it);
    m_calls.clear();

    std::for_each(m_callsUpdateDeferred.begin(), m_callsUpdateDeferred.end(), [](std::pair<CPHCall*, bool> pair)
    {
        if (pair.second)
            delete_call(pair.first);
    });
    m_callsUpdateDeferred.clear();
}

void CPHCommander::UpdateDeferred()
{
    for (auto entry : m_callsUpdateDeferred)
    {
        if (entry.second)
        {
            // m_calls.push_back(entry.first);

            if (!entry.first->cancelled())
                m_calls.push_back(entry.first);
            else
                // delete_call(entry.first);
{
    CPHCall* call = entry.first;
    delete_call(call);
}
        }

        /*
        else
        {
            auto callToDeleteIt = std::find(
                m_calls.begin(), m_calls.end(), entry.first);

            if (callToDeleteIt != m_calls.end())
            {
                delete_call(*callToDeleteIt);
                m_calls.erase(callToDeleteIt);
            }
        }
        */
    }

    m_callsUpdateDeferred.clear();
}
void CPHCommander::PurgeCancelled()
{
    m_calls.erase(
        std::remove_if(
            m_calls.begin(),
            m_calls.end(),
            [](CPHCall* call)
            {
                if (!call->cancelled())
                    return false;

                delete_call(call);
                return true;
            }),
        m_calls.end());

    for (auto it = m_callsUpdateDeferred.begin();
         it != m_callsUpdateDeferred.end();)
    {
        if (it->second && it->first->cancelled())
        {
            CPHCall* call = it->first;
            it = m_callsUpdateDeferred.erase(it);
            delete_call(call);
        }
        else
        {
            ++it;
        }
    }
}
void CPHCommander::update()
{
    ZoneScoped;

    // Prevent recursive update.
    if (m_updating)
        return;

    UpdateDeferred();

    m_updating = true;

    for (u32 i = 0; i < m_calls.size(); ++i)
    {
        CPHCall* call = m_calls[i];

        if (call->cancelled())
            continue;

        try
        {
            // m_calls[i]->check();
            call->check();

            // if (m_calls[i]->obsolete())
            if (call->obsolete())
                call->cancel();
        }
        catch (...)
        {
            // remove_call(m_calls.begin() + i);
            // i--;
            call->cancel();
        }

        // Physical deletion is deferred until
        // the current update has completed.
    }

    m_updating = false;

    PurgeCancelled();
}

void CPHCommander::update_threadsafety()
{
    lock.Enter();
    update();
    lock.Leave();
}

void CPHCommander::add_call_threadsafety(CPHCondition* condition, CPHAction* action)
{
    lock.Enter();
    add_call(condition, action);
    lock.Leave();
}

void CPHCommander::add_call(CPHCondition* condition, CPHAction* action)
{
    m_calls.emplace_back(xr_new<CPHCall>(condition, action));
}

void CPHCommander::AddCallDeferred(CPHCondition* condition, CPHAction* action)
{
    m_callsUpdateDeferred.emplace(xr_new<CPHCall>(condition, action), true);
}

void CPHCommander::remove_call(PHCALL_I i)
{
    if (m_updating)
    {
        (*i)->cancel();
        return;
    }
#ifdef DEBUG
    const CPHCallOnStepCondition* esc = smart_cast<const CPHCallOnStepCondition*>((*i)->condition());
    const CPHConstForceAction* cfa = smart_cast<const CPHConstForceAction*>((*i)->action());
    if (esc && cfa)
    {
        Fvector f = cfa->force();
        float m = f.magnitude();
        if (m > EPS_S)
            f.mul(1.f / m);
        //Msg(" const force removed: force: %f,  remove step: %u  world step: %u, dir(%f, %f, %f) ",
        //    m, esc->step(), (u32)ph_world->StepsNum(), VPUSH(f));
    }
#endif
    delete_call(*i);
    m_calls.erase(i);
}

struct SFEqualPred
{
    CPHReqComparerV *cmp_condition, *cmp_action;
    SFEqualPred(CPHReqComparerV* cmp_c, CPHReqComparerV* cmp_a)
    {
        cmp_condition = cmp_c;
        cmp_action = cmp_a;
    }
    bool operator()(CPHCall* call) { return call->equal(cmp_condition, cmp_action); }
};
struct SFRemovePred2
{
    CPHReqComparerV *cmp_condition, *cmp_action;
    SFRemovePred2(CPHReqComparerV* cmp_c, CPHReqComparerV* cmp_a)
    {
        cmp_condition = cmp_c;
        cmp_action = cmp_a;
    }
    bool operator()(CPHCall* call)
    {
        if (call->equal(cmp_condition, cmp_action))
        {
            delete_call(call);
            return true;
        }
        return false;
    }
};

PHCALL_I CPHCommander::find_call(CPHReqComparerV* cmp_condition, CPHReqComparerV* cmp_action)
{
    return std::find_if(m_calls.begin(), m_calls.end(), SFEqualPred(cmp_condition, cmp_action));
}

bool CPHCommander::has_call(CPHReqComparerV* cmp_condition, CPHReqComparerV* cmp_action)
{
    return find_call(cmp_condition, cmp_action) != m_calls.end();
}

void CPHCommander::remove_call(
    CPHReqComparerV* cmp_condition,
    CPHReqComparerV* cmp_action)
{
    // m_calls.erase(std::remove_if(
    //     m_calls.begin(), m_calls.end(),
    //     SFRemovePred2(cmp_condition, cmp_action)),
    //     m_calls.end());

    for (auto* call : m_calls)
    {
        if (call->equal(cmp_condition, cmp_action))
            call->cancel();
    }

    for (const auto& entry : m_callsUpdateDeferred)
    {
        if (entry.second &&
            entry.first->equal(cmp_condition, cmp_action))
        {
            entry.first->cancel();
        }
    }

    if (!m_updating)
        PurgeCancelled();
}

bool CPHCommander::add_call_unique(
    CPHCondition* condition, CPHReqComparerV* cmp_condition, CPHAction* action, CPHReqComparerV* cmp_action)
{
    if (m_calls.end() == find_call(cmp_condition, cmp_action))
    {
        add_call(condition, action);
        return true;
    }
    return false;
}

struct SRemovePred1
{
    CPHReqComparerV* cmp_object;
    SRemovePred1(CPHReqComparerV* cmp_o) { cmp_object = cmp_o; }
    bool operator()(CPHCall* call)
    {
        if (call->is_any(cmp_object))
        {
            delete_call(call);
            return true;
        }
        else
            return false;
    }
};

void CPHCommander::remove_calls_threadsafety(CPHReqComparerV* cmp_object)
{
    lock.Enter();
    remove_calls(cmp_object);
    lock.Leave();
}

void CPHCommander::remove_calls(
    CPHReqComparerV* cmp_object)
{
    // m_calls.erase(std::remove_if(
    //     m_calls.begin(), m_calls.end(),
    //     SRemovePred1(cmp_object)), m_calls.end());

    RemoveCallsDeferred(cmp_object);

    if (!m_updating)
        PurgeCancelled();
}

void CPHCommander::RemoveCallsDeferred(
    CPHReqComparerV* comparer)
{
    for (const auto& call : m_calls)
    {
        if (call->is_any(comparer))
        {
            // m_callsUpdateDeferred.emplace(call, false);
            call->cancel();
        }
    }

    for (const auto& entry : m_callsUpdateDeferred)
    {
        if (entry.second &&
            entry.first->is_any(comparer))
        {
            entry.first->cancel();
        }
    }
}

