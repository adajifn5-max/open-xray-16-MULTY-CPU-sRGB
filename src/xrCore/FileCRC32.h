#pragma once

XRCORE_API void getFileCrc32(IReader* F, pcstr filePath, u32& outCrc, bool parseIncludes = true); // sets the value of outCrc
XRCORE_API void addFileCrc32(IReader* F, pcstr filePath, u32& outCrc, bool parseIncludes = true); // just adds to outCrc

// 2.11.3-4: use the same include resolver as the compiler. False disables cache.
using ShaderIncludeOpen = IReader* (*)(pcstr name);
XRCORE_API bool getShaderFileCrc32(IReader* source, u32& outCrc, ShaderIncludeOpen openInclude);
