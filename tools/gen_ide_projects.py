r"""Generate OpenVSRO.sln and the ide\*.vcxproj / *.vcxproj.filters files.

    py tools\gen_ide_projects.py

The solution is laid out like the original SRO_Server.sln: numbered solution folders
(10-Library, 20-Framework, 30-Common Servers, 40-ContentsServers, 50-Tools, 60-Client) with one
project per library, framework, server and client part. The numbers exist only in the solution:
the folders on disk keep the original source tree (JMX_Library, JMX_ServerFramework,
JMX_CommonServers, SilkroadOnline\...), so nothing on disk is renamed or moved.

The build itself is always the repository's build (targets.py through build.cmd and Ninja): the
projects are MSBuild "Makefile" projects, so the IDE runs build.cmd and uses the rest only for
navigation and IntelliSense. The targets, the output files and each project's defines and include
folders come from targets.py. A project whose code has no target of its own (BSLib, BSNet,
EngineCommon, NavMesh_new, ServerCommon, the quest scripts, ...: they are compiled into the
targets that use them) is there for navigation only and is left out of the solution build;
ServerFramework builds "all", the libraries. The built projects form a dependency chain, so the
IDE never runs two builds at once.

Why the file lists are written out instead of using <ClCompile Include="...\**\*.cpp" />:
Visual Studio cannot put wildcard items into folders (Solution Explorer shows one flat list per
project) and warns about them on every load - "Wildcards and/or some other MSBuild constructs
used in project item definitions are not supported by the project editor". Rider resolves them
and shows the tree, which is why the two IDEs looked different. With the files listed and a
matching .vcxproj.filters, both show the same folders and neither warns. Run this script again
after adding or removing source files (or let Visual Studio do it: with real items it can add
and remove files itself).

Inside a project the folders mirror the source tree below the project's root; a project with
several roots gets one top folder per root.

Two configurations on two platforms, all the same build:

    Release|Win32   build.cmd <target>                 /O2 /GL + /LTCG, output in build\bin  (what ships)
    Debug|Win32     build.cmd FAST=1 <target>          no /GL, no /LTCG, output in build\fast\bin
    Release|x64     build.cmd ARCH=x64 <target>        as Release, 64-bit, output in build\x64\bin
    Debug|x64       build.cmd FAST=1 ARCH=x64 <target> as Debug, 64-bit, output in build\x64\fast\bin

The x64 platform is the ARCH=x64 option of targets.py. A project whose target a platform does
not define (the launcher on x64, for example) is there for
navigation only on that platform and is not built there.

FAST=1 is the FAST option of targets.py: the code
generation runs in the parallel compile instead of the single threaded LTCG link, which turns
SR_GameServer's 13 minute link into a short one. Both configurations are /Z7 /DEBUG builds with
a PDB next to the exe, so both can be debugged; Debug is the one to use while working, Release
the one to compare against the originals.
"""
import os
import subprocess
import sys
import uuid

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IDE = os.path.join(ROOT, 'ide')

# A namespace of our own, so every GUID is stable: the same name always gives the same GUID and
# regenerating never changes the solution.
NS = uuid.UUID('6f5f4a1e-4a2d-5b7c-9e1f-0c3a8d2b6e74')

# The GUIDs the solution already had. Pinned so that regenerating keeps the identity of the
# projects and no one's .suo, .user or Rider settings are thrown away.
PINNED = {
    'SR_GameServer':  '{F468163B-C98B-5772-B728-9AA68ECCB7C7}',
    'GFXFileManager': '{E2D92AE6-5DFE-54A5-9D79-2E140408FB77}',
    'Launcher':       '{DE6BC5CD-C354-5329-BA0A-C0FCB2313983}',
    'Client':         '{47E0E1B5-565B-5F8F-BF29-A433397D83B9}',
    'Solution Items': '{C370682F-627D-5FCC-885A-B82FAC3C2176}',
    'OpenVSRO.sln':   '{14208B11-C63C-5FF7-B490-81930E3DA367}',
}

SOURCES = 'cpp', 'c'
HEADERS = 'h', 'hpp', 'inl'
OTHERS = 'rc', 'def'

# What every compile of targets.py defines (CFLAGS), without the code generation switches; the
# defines and include folders of a project beyond these come from its compiles in targets.py.
DEFINES = ('WIN32;NDEBUG;_WINDOWS;_WIN32_WINNT=0x0500;WIN32_LEAN_AND_MEAN;'
           '_CRT_SECURE_NO_WARNINGS;_CRT_NONSTDC_NO_WARNINGS;_WINSOCK_DEPRECATED_NO_WARNINGS;'
           '_CRT_SECURE_NO_DEPRECATE;_ITERATOR_DEBUG_LEVEL=1')
# The C++ library, MFC and Windows SDK headers come from the projects' v145 toolset (its
# default include path), the same headers toolchain\env.cmd gives the build.
INCLUDES = [
    '$(RepoRoot)', '$(RepoRoot)JMX_Library', '$(RepoRoot)JMX_ServerFramework',
    '$(RepoRoot)JMX_CommonServers',
]
# Visual Studio 2026: the MSVC v145 toolset, the newest installed Windows 10/11 SDK; the
# solution header of the IDE version that writes it.
PLATFORM_TOOLSET = 'v145'
VC_PROJECT_VERSION = '18.0'
SLN_VS_MAJOR = '18'
SLN_VS_VERSION = '18.12.12412.261'

LIB, FW, COMMON, CONTENTS, TOOLS, CLIENT = ('10-Library', '20-Framework', '30-Common Servers',
                                           '40-ContentsServers', '50-Tools', '60-Client')
# The solution folders, in this order (the numbers sort them in the IDE as well).
SOLUTION_FOLDERS = [LIB, FW, COMMON, CONTENTS, TOOLS, CLIENT]
# Solution folders inside another one: (name, parent). ServiceManager (50-Tools\ServiceManager)
# holds the service manager console, its CommonGuiControl.dll and its plugins
# (JMX_CommonServers\Tools\ServiceManager).
SMC = 'ServiceManager'
SUBFOLDERS = [(SMC, TOOLS)]
SMC_ROOT = 'JMX_CommonServers/Tools/ServiceManager'
SMC_PLUGINS = [('ServerControl', 'smc_servercontrol'), ('Notice', 'smc_notice'),
               ('SR_Notice', 'smc_srnotice'), ('IPBlock', 'smc_ipblock'),
               ('UserStatistics', 'smc_userstatistics'), ('UserControl', 'smc_usercontrol'),
               ('SR_UserPunishment', 'smc_userpunishment'), ('Security', 'smc_security'),
               ('CAS', 'smc_cas'), ('ConcurrentUserLog', 'smc_concurrentuserlog'),
               ('SR_Scheduler', 'smc_scheduler'), ('ModulePatch', 'smc_modulepatch'),
               ('SR_UserLog', 'smc_userlog'), ('SR_Statistics', 'smc_statistics'),
               ('SR_UserEdit', 'smc_useredit'), ('SR_UserData', 'smc_userdata')]

# Each project: the solution folder, the name, the build.cmd target (None: navigation only), the
# source roots, source path prefixes to leave out, and the target whose compile flags give the
# project's defines and include folders (None: the project's own target, or the first build of
# the files). The target, its output file (the debugger's command) and the flags come from
# targets.py, the build description.
PROJECTS = [
    (LIB, 'BSLib', None, ['JMX_Library/BSLib'], [], None),
    (LIB, 'BSNet', None, ['JMX_Library/BSNet'], [], None),
    (LIB, 'EngineCommon', None, ['JMX_Library/EngineCommon'], [], None),
    (LIB, 'GFXFileManager', 'gfxfilemanager',
     [('JMX_Library/gfx/GFXFileManager', 'DLL'), ('JMX_Library/GFXFileManager', 'Interface')],
     [], None),
    (LIB, 'gfxmainframe', None, ['JMX_Library/gfx/gfxmainframe'], [], 'client'),
    (LIB, 'NavMesh_new', None, ['JMX_Library/NavMesh_new'], [], None),
    (LIB, 'ThirdParty', None, ['ThirdParty'], [], None),
    (FW, 'ClientNet', None, ['Common/Framework'], [], 'client'),
    (FW, 'ServerFramework', 'all', ['JMX_ServerFramework'], [], None),
    (COMMON, 'AgentServer', 'agent', ['JMX_CommonServers/AgentServer'], [], None),
    (COMMON, 'CertificationServer', 'cert', ['JMX_CommonServers/CertificationServer'], [], None),
    (COMMON, 'DownloadServer', 'download', ['JMX_CommonServers/DownloadServer'], [], None),
    (COMMON, 'FarmManager', 'farm', ['JMX_CommonServers/FarmManager'], [], None),
    (COMMON, 'GatewayServer', 'gateway', ['JMX_CommonServers/GatewayServer'],
     ['JMX_CommonServers/GatewayServer/ImageTrans/'], None),
    (COMMON, 'ImageTrans', 'imagetrans', ['JMX_CommonServers/GatewayServer/ImageTrans'], [], None),
    (COMMON, 'GlobalManager', 'global', ['JMX_CommonServers/GlobalManager'], [], None),
    (COMMON, 'MachineManager', 'machine', ['JMX_CommonServers/MachineManager'], [], None),
    (CONTENTS, 'SR_GameServer', 'gameserver', ['SilkroadOnline/Server/SR_GameServer'],
     ['SilkroadOnline/Server/SR_GameServer/Quest/'], None),
    (CONTENTS, 'SR_Quest', None, ['SilkroadOnline/Server/SR_GameServer/Quest'], [],
     'gameserver'),
    (CONTENTS, 'SR_ShardManager', 'shard', ['SilkroadOnline/Server/SR_ShardManager'], [], None),
    (CONTENTS, 'ServerCommon', None, ['SilkroadOnline/Server/ServerCommon'], [], 'shard'),
    (CLIENT, 'Client', 'client', ['SilkroadOnline/Client/client'], [], None),
    (CLIENT, 'Landscape', None, ['SilkroadOnline/Client/Landscape'], [], 'client'),
    (CLIENT, 'Launcher', 'launcher', ['SilkroadOnline/Client/Launcher'], [], None),
    (CLIENT, 'Replacer', 'replacer', ['SilkroadOnline/Client/Replacer'], [], None),
    (SMC, 'SMC', 'smc', [(SMC_ROOT + '/SMC', 'SMC'), (SMC_ROOT + '/Framework', 'Framework')],
     [], None),
    (SMC, 'CommonGuiControl', 'smc_commongui', [SMC_ROOT + '/CommonGuiControl'], [], None),
    (SMC, 'VerData', 'verdata', [SMC_ROOT + '/Plugins/ModulePatch/VerData'], [], None),
    (SMC, 'MailSender', 'mailsender', [SMC_ROOT + '/Plugins/SR_UserPunishment/MailSender'], [],
     None),
    (SMC, 'SMPluginsCommon', None, [SMC_ROOT + '/Plugins/Common'], [], 'smc_scheduler'),
] + [(SMC, name, target, [SMC_ROOT + '/Plugins/' + name],
      [SMC_ROOT + '/Plugins/ModulePatch/VerData/',
       SMC_ROOT + '/Plugins/SR_UserPunishment/MailSender/'], None)
     for name, target in SMC_PLUGINS]


def build_description(platform):
    """The FAST configuration of targets.py for a platform (tools\\gen_ninja.py reads it)."""
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import gen_ninja
    macros = [('FAST', '1'), ('DXSDK_LIB', '')]
    if platform == 'x64':
        macros.append(('ARCH', 'x64'))
    b, _ = gen_ninja.describe(macros)
    return b


def reachable(b, name):
    """The compiles (source, object, command) a target or alias builds, in build order."""
    seen, stack = set(), [name]
    while stack:
        t = stack.pop()
        if t in b.aliases:
            stack += b.aliases[t]
            continue
        e = b.edges.get(t.lower())
        if e is None or t.lower() in seen:
            continue
        seen.add(t.lower())
        stack += e['ins']
    return [c for c in b.compiles if c[1].lower() in seen]


def project_settings(b, target, roots, flags_from):
    """(output file, extra defines, extra include folders) of a project from targets.py."""
    output = None
    if target:
        if target not in b.aliases:
            sys.exit('%s is no target of targets.py' % target)
        outs = b.aliases[target]
        if len(outs) == 1 and outs[0].lower().endswith(('.exe', '.dll')):
            # The path below the bin folder (SMC plugins: SMPlugins\\<name>.dll).
            output = outs[0].split('\\bin\\', 1)[-1]
    paths = [(r[0] if isinstance(r, tuple) else r).replace('/', '\\') + '\\' for r in roots]
    source = flags_from or target
    compiles = reachable(b, source) if source else b.compiles
    cmd = next((c[2] for c in compiles if c[0].startswith(tuple(paths))), None)
    if cmd is None:
        cmd = next((c[2] for c in b.compiles if c[0].startswith(tuple(paths))), '')
    base_defs = set(DEFINES.split(';'))
    base_incs = {'.', 'JMX_Library', 'JMX_ServerFramework', 'JMX_CommonServers'}
    defines, includes = [], []
    for w in cmd.split():
        if w.startswith('/D') and w[2:] not in base_defs:
            defines.append(w[2:].replace('\\"', '&quot;'))
        elif w.startswith('/I') and w[2:] not in base_incs:
            includes.append('$(RepoRoot)' + w[2:])
    return output, defines, includes


# The configurations: name, platform, the macros build.cmd gets before the target, the build folder.
CONFIGS = [('Release', 'Win32', '', 'build'),
           ('Debug', 'Win32', 'FAST=1 ', 'build\\fast'),
           ('Release', 'x64', 'ARCH=x64 ', 'build\\x64'),
           ('Debug', 'x64', 'FAST=1 ARCH=x64 ', 'build\\x64\\fast')]
PLATFORMS = ['Win32', 'x64']
# The define of a FAST build (targets.py; the build type in the server window's footer).
FAST_DEFINE = 'OPENVSRO_FAST_BUILD'
# What the compiler defines itself for x64, for IntelliSense.
X64_DEFINES = ['_WIN64', '_M_X64', '_M_AMD64']


def int_dir(platform):
    """The IDE's own (unused) intermediate folder; Win32 keeps its old place."""
    if platform == 'Win32':
        return '$(RepoRoot)build\\obj\\ide\\$(ProjectName)\\$(Configuration)\\'
    return '$(RepoRoot)build\\obj\\ide\\$(ProjectName)\\%s\\$(Configuration)\\' % platform


def built_on(descriptions, target):
    """The platforms whose build description defines the target."""
    return [p for p in PLATFORMS if target and target in descriptions[p].aliases]

VCXPROJ_TYPE = '{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}'
FOLDER_TYPE = '{2150E333-8FDC-42A3-9474-1A3956D46DE8}'


def guid(name):
    if name in PINNED:
        return PINNED[name]
    return '{%s}' % str(uuid.uuid5(NS, name)).upper()


def tracked(root):
    """Every file git knows about under root, so nothing generated or left over gets in."""
    out = subprocess.check_output(['git', 'ls-files', '-z', '--', root], cwd=ROOT)
    return [p for p in out.decode('utf-8').split('\0') if p]


def classify(path):
    ext = path.rsplit('.', 1)[-1].lower() if '.' in path else ''
    if ext in SOURCES:
        return 'ClCompile'
    if ext in HEADERS:
        return 'ClInclude'
    if ext in OTHERS:
        return 'None'
    return None


def items(roots, exclude=()):
    """[(item kind, path relative to ide\\, folder in Solution Explorer)], sorted.

    With one root the folders are the directories below it; with several roots each root is a
    top folder of its own, named after its last path part or the label given with it
    ((root, label) instead of root).
    """
    found = []
    for root in roots:
        label = None
        if isinstance(root, tuple):
            root, label = root
        paths = [p for p in tracked(root) if classify(p)
                 and not any(p.startswith(x) for x in exclude)]
        label = label or root.rsplit('/', 1)[-1]
        for path in paths:
            parts = path[len(root) + 1:].split('/')[:-1]   # the directories, without the file
            if len(roots) > 1:
                parts.insert(0, label)
            found.append((classify(path), '..\\' + path.replace('/', '\\'),
                          '\\'.join(parts)))
    return sorted(found, key=lambda i: (i[2].lower(), i[1].lower()))


def folders(found):
    """Every folder of the project and all of its parents, parents first."""
    all_of_them = set()
    for _, _, folder in found:
        if not folder:
            continue
        parts = folder.split('\\')
        for n in range(1, len(parts) + 1):
            all_of_them.add('\\'.join(parts[:n]))
    return sorted(all_of_them, key=lambda f: (f.count('\\'), f.lower()))


def write(path, text):
    with open(path, 'w', encoding='utf-8-sig', newline='\r\n') as f:
        f.write(text.replace('\r\n', '\n'))
    print('    ' + os.path.relpath(path, ROOT))


def project_header(out, name, comment):
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.extend(comment)
    out.append('<Project DefaultTargets="Build" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <ItemGroup Label="ProjectConfigurations">')
    for cfg in CONFIGS:
        out.append('    <ProjectConfiguration Include="%s|%s">' % (cfg[0], cfg[1]))
        out.append('      <Configuration>%s</Configuration>' % cfg[0])
        out.append('      <Platform>%s</Platform>' % cfg[1])
        out.append('    </ProjectConfiguration>')
    out.append('  </ItemGroup>')
    out.append('  <PropertyGroup Label="Globals">')
    out.append('    <VCProjectVersion>%s</VCProjectVersion>' % VC_PROJECT_VERSION)
    out.append('    <ProjectGuid>%s</ProjectGuid>' % guid(name))
    out.append('    <ProjectName>%s</ProjectName>' % name)
    out.append('    <Keyword>MakeFileProj</Keyword>')
    out.append('    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>')
    out.append('  </PropertyGroup>')
    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />')
    out.append('  <PropertyGroup Label="Configuration">')
    out.append('    <ConfigurationType>Makefile</ConfigurationType>')
    out.append('    <PlatformToolset>%s</PlatformToolset>' % PLATFORM_TOOLSET)
    out.append('  </PropertyGroup>')
    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />')
    out.append('  <ImportGroup Label="PropertySheets">')
    out.append('    <Import Project="OpenVSRO.props" />')
    out.append('  </ImportGroup>')


def project_items(out, found):
    for kind in ('ClCompile', 'ClInclude', 'None'):
        group = [i for i in found if i[0] == kind]
        if not group:
            continue
        out.append('  <ItemGroup>')
        out.extend('    <%s Include="%s" />' % (kind, path) for _, path, _ in group)
        out.append('  </ItemGroup>')
    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />')
    out.append('</Project>')


def vcxproj(descriptions, folder, name, target, roots, exclude, flags_from):
    found = items(roots, exclude)
    platforms = built_on(descriptions, target)
    # The settings of each platform; a platform that does not build the project takes those
    # of the one that does (navigation only).
    settings = {}
    for platform in PLATFORMS:
        source = platform if (platform in platforms or not platforms) else platforms[0]
        settings[platform] = project_settings(descriptions[source],
                                              target if platforms else None, roots,
                                              flags_from)

    out = []
    if target:
        comment = ['<!-- %s (%s): "build.cmd %s" of the repository (targets.py), driven from the IDE.'
                   % (name, folder, target),
                   '     ConfigurationType "Makefile" means the IDE never compiles anything itself - it runs',
                   '     build.cmd, which puts the Visual Studio 2026 (v145) toolchain on PATH first.']
    else:
        comment = ['<!-- %s (%s): for navigation and IntelliSense only. Its code has no build target of'
                   % (name, folder),
                   '     its own: the exes that use it compile it, so the project is not part of the',
                   '     solution build.']
    comment.append('     Written by tools\\gen_ide_projects.py; run it again after adding or removing files. -->')
    project_header(out, name, comment)

    for cfg, platform, macro, build in CONFIGS:
        output, defines, includes = settings[platform]
        # The descriptions are the FAST ones, so their compiles carry FAST_DEFINE in every
        # configuration; it belongs only to the FAST ones (added back below).
        defines = [d for d in defines if d != FAST_DEFINE]
        inc = ';'.join(['$(OpenVsroIncludes)'] + includes)
        extra = ([FAST_DEFINE] if 'FAST=1' in macro else []) + (
            X64_DEFINES if platform == 'x64' else [])
        defs = ';'.join(['$(OpenVsroDefines)'] + extra + defines +
                        ['$(NMakePreprocessorDefinitions)'])
        built = platform in platforms
        cond = "'$(Configuration)|$(Platform)'=='%s|%s'" % (cfg, platform)
        exe = '$(RepoRoot)%s\\bin\\%s' % (build, output) if output and built else ''
        out.append('  <PropertyGroup Condition="%s">' % cond)
        out.append('    <OutDir>$(RepoRoot)%s\\bin\\</OutDir>' % build)
        out.append('    <IntDir>%s</IntDir>' % int_dir(platform))
        if built:
            out.append('    <NMakeBuildCommandLine>$(OpenVsroBuild) %s%s</NMakeBuildCommandLine>'
                       % (macro, target))
            out.append('    <NMakeReBuildCommandLine>$(OpenVsroBuild) %sclean %s</NMakeReBuildCommandLine>'
                       % (macro, target))
            out.append('    <NMakeCleanCommandLine>$(OpenVsroBuild) %sclean</NMakeCleanCommandLine>' % macro)
        if exe:
            out.append('    <NMakeOutput>%s</NMakeOutput>' % exe)
        out.append('    <NMakePreprocessorDefinitions>%s</NMakePreprocessorDefinitions>' % defs)
        out.append('    <NMakeIncludeSearchPath>%s</NMakeIncludeSearchPath>' % inc)
        if exe.endswith('.exe'):
            out.append('    <LocalDebuggerCommand>%s</LocalDebuggerCommand>' % exe)
            out.append('    <LocalDebuggerWorkingDirectory>$(RepoRoot)%s\\bin</LocalDebuggerWorkingDirectory>'
                       % build)
            out.append('    <DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>')
        out.append('  </PropertyGroup>')

    project_items(out, found)
    write(os.path.join(IDE, name + '.vcxproj'), '\n'.join(out) + '\n')
    return found


def filters(name, found):
    out = []
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.append('<!-- The Solution Explorer folders of %s.vcxproj: the source tree, one folder per' % name)
    out.append('     directory. Written by tools\\gen_ide_projects.py. -->')
    out.append('<Project ToolsVersion="4.0" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <ItemGroup>')
    for folder in folders(found):
        out.append('    <Filter Include="%s">' % folder)
        out.append('      <UniqueIdentifier>%s</UniqueIdentifier>' % guid(name + '/' + folder))
        out.append('    </Filter>')
    out.append('  </ItemGroup>')
    for kind in ('ClCompile', 'ClInclude', 'None'):
        group = [i for i in found if i[0] == kind]
        if not group:
            continue
        out.append('  <ItemGroup>')
        for _, path, folder in group:
            if folder:
                out.append('    <%s Include="%s"><Filter>%s</Filter></%s>' % (kind, path, folder, kind))
            else:
                out.append('    <%s Include="%s" />' % (kind, path))
        out.append('  </ItemGroup>')
    out.append('</Project>')
    write(os.path.join(IDE, name + '.vcxproj.filters'), '\n'.join(out) + '\n')


def props():
    out = []
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.append('<!-- Settings every ide\\*.vcxproj shares. The build itself is the repository\'s build (targets.py):')
    out.append('     these are MSBuild Makefile projects, so the IDE only runs build.cmd and uses the values')
    out.append('     below for navigation and IntelliSense. Written by tools\\gen_ide_projects.py. -->')
    out.append('<Project ToolsVersion="4.0" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <PropertyGroup>')
    out.append("    <RepoRoot>$([System.IO.Path]::GetFullPath('$(MSBuildThisFileDirectory)..\\'))</RepoRoot>")
    out.append('    <OpenVsroBuild>"$(RepoRoot)build.cmd"</OpenVsroBuild>')
    out.append('    <!-- CFLAGS of targets.py, without the code generation switches. -->')
    out.append('    <OpenVsroDefines>%s</OpenVsroDefines>' % DEFINES)
    out.append('    <OpenVsroIncludes>%s</OpenVsroIncludes>' % ';'.join(INCLUDES))
    out.append('    <NMakeForcedIncludes>$(RepoRoot)JMX_Library\\BSLib\\Toolset.h</NMakeForcedIncludes>')
    out.append('    <AdditionalOptions>/std:c++20 /permissive-</AdditionalOptions>')
    out.append('  </PropertyGroup>')
    out.append('</Project>')
    write(os.path.join(ROOT, 'ide', 'OpenVSRO.props'), '\n'.join(out) + '\n')


def solution(descriptions):
    # (solution folder, name, the platforms whose solution build builds it)
    projects = [(p[0], p[1], built_on(descriptions, p[2])) for p in PROJECTS]
    out = []
    out.append('')
    out.append('Microsoft Visual Studio Solution File, Format Version 12.00')
    out.append('# Visual Studio Version %s' % SLN_VS_MAJOR)
    out.append('VisualStudioVersion = %s' % SLN_VS_VERSION)
    out.append('MinimumVisualStudioVersion = 10.0.40219.1')
    for folder in SOLUTION_FOLDERS + [sub for sub, _ in SUBFOLDERS]:
        out.append('Project("%s") = "%s", "%s", "%s"' % (FOLDER_TYPE, folder, folder, guid(folder)))
        out.append('EndProject')
    # The built projects depend on each other in a chain, so the IDE runs one build at a time:
    # several builds at once would compile the shared libraries (BSLib, BSNet, ServerFramework)
    # into the same object files together (and share Ninja's log). The build itself compiles in
    # parallel. One chain per platform, so a project that one platform does not build (and the
    # IDE skips there) never breaks the other platform's chain.
    previous = dict.fromkeys(PLATFORMS)
    for _, name, built in projects:
        out.append('Project("%s") = "%s", "ide\\%s.vcxproj", "%s"'
                   % (VCXPROJ_TYPE, name, name, guid(name)))
        deps = []
        if built:
            for platform in PLATFORMS:
                if previous[platform] and previous[platform] not in deps:
                    deps.append(previous[platform])
        if deps:
            out.append('\tProjectSection(ProjectDependencies) = postProject')
            for dep in deps:
                out.append('\t\t%s = %s' % (guid(dep), guid(dep)))
            out.append('\tEndProjectSection')
        for platform in built:
            previous[platform] = name
        out.append('EndProject')
    out.append('Project("%s") = "Solution Items", "Solution Items", "%s"'
               % (FOLDER_TYPE, guid('Solution Items')))
    out.append('\tProjectSection(SolutionItems) = preProject')
    for f in ('targets.py', 'README.md', 'build.cmd', 'tools\\setup.ps1',
              'tools\\gen_ide_projects.py', 'toolchain\\env.cmd'):
        out.append('\t\t%s = %s' % (f, f))
    out.append('\tEndProjectSection')
    out.append('EndProject')
    out.append('Global')
    out.append('\tGlobalSection(SolutionConfigurationPlatforms) = preSolution')
    for cfg in CONFIGS:
        out.append('\t\t%s|%s = %s|%s' % (cfg[0], cfg[1], cfg[0], cfg[1]))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(ProjectConfigurationPlatforms) = postSolution')
    for _, name, built in projects:
        for cfg in CONFIGS:
            out.append('\t\t%s.%s|%s.ActiveCfg = %s|%s'
                       % (guid(name), cfg[0], cfg[1], cfg[0], cfg[1]))
            if cfg[1] in built:
                out.append('\t\t%s.%s|%s.Build.0 = %s|%s'
                           % (guid(name), cfg[0], cfg[1], cfg[0], cfg[1]))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(SolutionProperties) = preSolution')
    out.append('\t\tHideSolutionNode = FALSE')
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(NestedProjects) = preSolution')
    for folder, name, _ in projects:
        out.append('\t\t%s = %s' % (guid(name), guid(folder)))
    for sub, parent in SUBFOLDERS:
        out.append('\t\t%s = %s' % (guid(sub), guid(parent)))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(ExtensibilityGlobals) = postSolution')
    out.append('\t\tSolutionGuid = %s' % guid('OpenVSRO.sln'))
    out.append('\tEndGlobalSection')
    out.append('EndGlobal')
    write(os.path.join(ROOT, 'OpenVSRO.sln'), '\n'.join(out) + '\n')


def main():
    if not os.path.exists(os.path.join(ROOT, '.git')):
        sys.exit('run this from a checkout: the file lists come from "git ls-files"')
    if not os.path.isdir(IDE):
        os.makedirs(IDE)
    print('writing:')
    props()
    total = 0
    names = []
    descriptions = {p: build_description(p) for p in PLATFORMS}
    for project in PROJECTS:
        found = vcxproj(descriptions, *project)
        filters(project[1], found)
        total += len(found)
        names.append(project[1])
    solution(descriptions)
    # Project files of earlier layouts.
    for f in os.listdir(IDE):
        base = f.split('.vcxproj')[0]
        if f.endswith(('.vcxproj', '.vcxproj.filters')) and base not in names:
            os.remove(os.path.join(IDE, f))
            print('    removed ide\\' + f)
    print('%d projects in %d solution folders, %d files, %d configurations'
          % (len(names), len(SOLUTION_FOLDERS) + len(SUBFOLDERS), total, len(CONFIGS)))


if __name__ == '__main__':
    main()
