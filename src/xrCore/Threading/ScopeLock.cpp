// #include "stdafx.h"
#include "stdafx_c2.h"
#include "ScopeLock.hpp"
#include "Threading/Lock.hpp"
#include "xrDebug.h"

ScopeLock::ScopeLock(Lock* SyncObject) : syncObject(SyncObject)
{
    R_ASSERT(syncObject);
    syncObject->Enter();
}

ScopeLock::~ScopeLock()
{
    syncObject->Leave();
}
