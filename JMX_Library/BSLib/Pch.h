#pragma once

// The precompiled header of the Visual Studio 2026 builds (targets.py PCH, tools\gen_ninja.py):
// force-included ahead of every C++ source, right after BSLib\Toolset.h. It holds system headers
// only, the Windows SDK and the C++ library: they are nearly all of what a source file includes
// and they never change. No header of the repository belongs in here, for two reasons: a change
// would rebuild everything, and a source that forgets an include would compile only with the PCH.
// A source still includes what it uses; PCH=0 builds without this file and CI checks that.

// The order the network code needs: winsock2.h ahead of windows.h.
#include <winsock2.h>
#include <windows.h>

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <algorithm>
#include <deque>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// The client: Direct3D 9 and D3DX (the include path of targets.py decides which SDK).
#ifdef SRO_CLIENT
#include <mmsystem.h>
#include <d3d9.h>
#include <d3dx9.h>
#endif
