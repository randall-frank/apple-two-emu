# SCons build script for the Apple //e Emulator
#
# Targets:
#   scons              - build apple2e (curses) and apple2eg (graphics)
#   scons apple2e      - build curses version only (alias: curses)
#   scons apple2eg     - build graphics version only (aliases: gl, sdl)
#   scons all          - build both versions and stage into bin/
#   scons stage        - stage executables, ROM, and disk images into bin/
#   scons release      - build, stage, and archive bin/ (.zip on Windows, .tgz otherwise)
#   scons -c           - clean build artifacts
#   scons -h           - show build options

import os
import platform
import re
import shlex
import shutil
import tarfile
import zipfile
         
# ---------------------------------------------------------------------------
# Build options
# ---------------------------------------------------------------------------

opts = Variables(None, ARGUMENTS)
opts.Add(EnumVariable(
    'build_type',
    'Build optimization/debug profile',
    'release',
    allowed_values=('release', 'debug'),
))
opts.Add(EnumVariable(
    'ncurses',
    'Use ncurses for apple2e (auto, 1, or 0)',
    'auto',
    allowed_values=('auto', '1', '0'),
))
opts.Add(BoolVariable(
    'nobeep',
    'Disable curses beep() calls (-DNOBEEP)',
    False,
))
opts.Add(BoolVariable(
    'notime',
    'Disable ProDOS clock time() calls (-DNOTIME)',
    False,
))
opts.Add(BoolVariable(
    'strip',
    'Strip debug symbols from built executables',
    False,
))
opts.Add(BoolVariable(
    'stage',
    'Install executables, ROM, and missing disk images into bin/',
    True,
))
opts.Add('cc', 'Override C compiler (e.g. cc=clang)', '')
opts.Add('cflags', 'Additional C compiler flags', '')
opts.Add('ldflags', 'Additional linker flags', '')

# ---------------------------------------------------------------------------
# Source and asset definitions
# ---------------------------------------------------------------------------

COMMON_SRC = [
    'main.c',
    '6502.c',
    'mega2.c',
    'debug.c',
    'extras.c',
]

if platform.system().startswith("Wind"):
    COMMON_SRC.append('win32_funcs.c')    

GRAPHICS_SRC = [
    'graphics_sdl.c',
    # Old IrisGL version: 'graphics.c',
]

RO_ASSETS = [
    # os.path.join('disks', 'CDROM'),
    # os.path.join('disks', 'PRODOS'),
]

# Writable disk images are only seeded into bin/ when missing so local
# emulator writes are never clobbered on rebuild or removed by scons -c.
DISK_IMAGES = [
    os.path.join('disks', 's7d1.po'),
    os.path.join('disks', 's7d2.po'),
    os.path.join('disks', 's6d1.po'),
    os.path.join('disks', 's6d2.po'),
    os.path.join('disks', 's5d1.po'),
    os.path.join('disks', 's5d2.po'),
]

RUNTIME_ASSETS = [    
]

BIN_DIR = 'bin'
BUILD_DIR = 'build'

# ---------------------------------------------------------------------------
# Base environment
# ---------------------------------------------------------------------------

base_env = Environment(variables=opts)
Help(opts.GenerateHelpText(base_env))

if base_env['cc']:
    base_env.Replace(CC=base_env['cc'])

is_msvc = 'cl' in os.path.basename(base_env.get('CC', '')).lower() and 'clang' not in os.path.basename(base_env.get('CC', '')).lower()

if base_env['build_type'] == 'debug':
    base_env.Append(CCFLAGS=['/Od', '/Zi'] if is_msvc else ['-O0', '-g'])
else:
    base_env.Append(CCFLAGS=['/O2'] if is_msvc else ['-O2'])

if base_env['nobeep']:
    base_env.Append(CPPDEFINES=['NOBEEP'])

if base_env['notime']:
    base_env.Append(CPPDEFINES=['NOTIME'])

if base_env['cflags']:
    base_env.Append(CCFLAGS=shlex.split(base_env['cflags']))

if base_env['ldflags']:
    base_env.Append(LINKFLAGS=shlex.split(base_env['ldflags']))

base_env.Append(CPPPATH=['src'])

# Pick up a local SDL3 build
if platform.system().startswith("Wind"):
    sdl_dir =  os.path.join(os.getcwd(), "SDL3")
    if os.path.isdir(sdl_dir):
        base_env.Append(
            CPPPATH=[os.path.join(sdl_dir, 'include')],
            LIBPATH=[os.path.join(sdl_dir, 'lib', 'x64')],
            LIBS=['SDL3'],  # SCons automatically resolves this to SDL3.lib
        )
        sdl_dll = os.path.join(sdl_dir, 'lib', 'x64', 'SDL3.dll')
        RUNTIME_ASSETS.append(sdl_dll) 
    curs_dir =  os.path.join(os.getcwd(), "pdcurses")
    if os.path.isdir(sdl_dir):
        base_env.Append(
            CPPPATH=[os.path.join(curs_dir, 'include')],
            LIBPATH=[os.path.join(curs_dir, 'lib', 'x64')],
            LIBS=['User32', 'advapi32']
        )
    base_env.Append(
        # Optional: Use '/SUBSYSTEM:WINDOWS' if you don't want a console window popping up
        LINKFLAGS=['/SUBSYSTEM:CONSOLE'],
        CPPDEFINES=['_WIN32']
    )
           
# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

def try_parse_config(env, tool, args):
    """Run pkg-config safely and merge its flags into env."""
    if not shutil.which(tool):
        return False
    try:
        env.ParseConfig('{} {}'.format(tool, args))
        return True
    except (OSError, Exception):
        return False


def configure_curses(env, ncurses_mode, check_beep):
    """Detect curses/ncurses flags for apple2e."""
    configured = False

    if ncurses_mode in ('auto', '1'):
        if try_parse_config(env, 'pkg-config', '--cflags --libs ncurses'):
            env.Append(CPPDEFINES=['USE_NCURSES'])
            configured = True

    conf = env.Configure()
    if not configured:
        if ncurses_mode == '1':
            if not conf.CheckLibWithHeader('ncurses', 'ncurses.h', 'c'):
                print('ERROR: ncurses library/header not found.')
                Exit(1)
            env.Append(CPPDEFINES=['USE_NCURSES'])
        elif ncurses_mode == '0':
            if not conf.CheckLibWithHeader('curses', 'curses.h', 'c'):
                print('ERROR: curses library/header not found.')
                Exit(1)
            conf.CheckLib('termcap')
        else:
            if conf.CheckLibWithHeader('ncurses', 'ncurses.h', 'c'):
                env.Append(CPPDEFINES=['USE_NCURSES'])
            elif conf.CheckLibWithHeader('curses', 'curses.h', 'c'):
                conf.CheckLib('termcap')
            else:
                print('ERROR: Neither ncurses nor curses library/header found.')
                Exit(1)

    if check_beep and not conf.CheckFunc('beep'):
        print('NOTE: beep() not found; defining NOBEEP.')
        env.Append(CPPDEFINES=['NOBEEP'])

    conf.Finish()


def configure_sdl3(env):
    """Detect SDL3 compiler/linker flags for apple2eg."""
    if try_parse_config(env, 'pkg-config', '--cflags --libs sdl3'):
        return

    conf = env.Configure()
    if not conf.CheckLibWithHeader('SDL3', 'SDL3/SDL.h', 'c'):
        print('ERROR: SDL3 development headers/library not found.')
        print('       Install libsdl3-dev (or equivalent), or build with:')
        print('       scons apple2e')
        Exit(1)
    conf.Finish()


def maybe_strip(env, target_nodes):
    if base_env['strip'] and not is_msvc:
        strip_tool = shutil.which('strip')
        if strip_tool:
            env.AddPostAction(
                target_nodes,
                Action('strip "$TARGET"', 'Stripping $TARGET'),
            )


def stage_common_assets(env):
    """Install read-only assets and seed missing writable disk images into bin/."""
    staged = []

    filelist = DISK_IMAGES
    filelist.extend(RO_ASSETS)
    filelist.extend(RUNTIME_ASSETS)

    for src in filelist:
        if not os.path.exists(src):
            continue
        dst = os.path.join(BIN_DIR, os.path.basename(src))
        if not os.path.exists(dst):
            node = env.Command(dst, src, Copy('$TARGET', '$SOURCE'))
            env.NoClean(node)
            staged.extend(node)

    return staged


def read_version(header_path):
    """Extract A2E_VERSION from src/apple.h."""
    try:
        with open(header_path, 'r', encoding='utf-8') as fp:
            match = re.search(r'#define\s+A2E_VERSION\s+"([^"]+)"', fp.read())
            if match:
                return match.group(1)
    except OSError:
        pass
    return 'dev'


def create_release_archive(target, source, env):
    """Archive the bin/ directory (.zip on Windows, .tgz on other platforms)."""
    archive_path = str(target[0])
    bin_dir_abs = Dir('#{}'.format(BIN_DIR)).abspath

    if not os.path.isdir(bin_dir_abs):
        print('ERROR: {} directory does not exist.'.format(BIN_DIR))
        return 1

    if archive_path.lower().endswith('.zip'):
        with zipfile.ZipFile(archive_path, 'w', compression=zipfile.ZIP_DEFLATED) as zf:
            for root, _, files in os.walk(bin_dir_abs):
                for name in sorted(files):
                    full_path = os.path.join(root, name)
                    rel_path = os.path.relpath(full_path, bin_dir_abs).replace(os.sep, '/')
                    zf.write(full_path, '{}/{}'.format(BIN_DIR, rel_path))
    else:
        with tarfile.open(archive_path, 'w:gz') as tf:
            tf.add(bin_dir_abs, arcname=BIN_DIR)

    return 0


# ---------------------------------------------------------------------------
# Target selection
# ---------------------------------------------------------------------------

skip_config = base_env.GetOption('clean') or base_env.GetOption('help')
cli_targets = set(COMMAND_LINE_TARGETS)

want_release = 'release' in cli_targets
build_all = (
    (len(cli_targets) == 0)
    or ('all' in cli_targets)
    or ('stage' in cli_targets)
    or want_release
)
want_curses = build_all or ('apple2e' in cli_targets) or ('curses' in cli_targets)
want_gl = (
    build_all
    or ('apple2eg' in cli_targets)
    or ('gl' in cli_targets)
    or ('sdl' in cli_targets)
)

do_stage = base_env['stage'] or ('stage' in cli_targets) or want_release
common_staged = stage_common_assets(base_env) if do_stage else []

staged_all = list(common_staged)
all_targets = list(common_staged)

# ---------------------------------------------------------------------------
# Target 1: apple2e (curses / ncurses)
# ---------------------------------------------------------------------------

if want_curses:
    curses_env = base_env.Clone()
    if not skip_config:
        configure_curses(
            curses_env,
            base_env['ncurses'],
            check_beep=(not base_env['nobeep']),
        )

    curses_dir = os.path.join(BUILD_DIR, 'curses')
    curses_env.VariantDir(curses_dir, 'src', duplicate=0)
    curses_objs = [os.path.join(curses_dir, s) for s in COMMON_SRC]

    apple2e = curses_env.Program(os.path.join(curses_dir, 'apple2e'), curses_objs)
    maybe_strip(curses_env, apple2e)

    curses_alias_targets = list(apple2e)
    if do_stage:
        installed = base_env.Install(BIN_DIR, apple2e)
        curses_alias_targets.extend(installed)
        curses_alias_targets.extend(common_staged)
        staged_all.extend(installed)

    Alias('apple2e', curses_alias_targets)
    Alias('curses', curses_alias_targets)
    all_targets.extend(curses_alias_targets)

# ---------------------------------------------------------------------------
# Target 2: apple2eg
# ---------------------------------------------------------------------------

if want_gl:
    gl_env = base_env.Clone()
    gl_env.Append(CPPDEFINES=['USE_GL'])

    if not skip_config:
        configure_sdl3(gl_env)

    gl_dir = os.path.join(BUILD_DIR, "sdl3")
    gl_env.VariantDir(gl_dir, 'src', duplicate=0)

    # Generate graphics_fonts.c from pri.font and alt.font using build_font.c
    font_env = base_env.Clone()
    build_font = font_env.Program(
        os.path.join(gl_dir, 'build_font'),
        [os.path.join(gl_dir, 'build_font.c')],
    )
    src_dir_abs = Dir('#src').abspath
    graphics_fonts_c = font_env.Command(
        os.path.join(gl_dir, 'graphics_fonts.c'),
        [
            build_font[0],
            os.path.join('src', 'pri.font'),
            os.path.join('src', 'alt.font'),
        ],
        [
            Action('"${SOURCES[0].abspath}"', 'Generating $TARGET', chdir=src_dir_abs),
            Move('$TARGET', os.path.join(src_dir_abs, 'graphics_fonts.c')),
        ],
    )

    gl_sources = [os.path.join(gl_dir, s) for s in COMMON_SRC + GRAPHICS_SRC] + graphics_fonts_c

    apple2eg = gl_env.Program(os.path.join(gl_dir, 'apple2eg'), gl_sources)
    maybe_strip(gl_env, apple2eg)

    gl_alias_targets = list(apple2eg)
    if do_stage:
        installed = base_env.Install(BIN_DIR, apple2eg)
        gl_alias_targets.extend(installed)
        gl_alias_targets.extend(common_staged)
        staged_all.extend(installed)

    Alias('apple2eg', gl_alias_targets)
    Alias('sdl', gl_alias_targets)
    all_targets.extend(gl_alias_targets)

# ---------------------------------------------------------------------------
# Aggregate aliases & defaults
# ---------------------------------------------------------------------------

if do_stage:
    Alias('stage', staged_all)

if want_release:
    is_windows = platform.system().startswith('Wind')
    version = read_version(os.path.join('src', 'apple.h'))
    os_name = 'windows' if is_windows else platform.system().lower()
    arch = platform.machine().lower() or 'unknown'
    ext = 'zip' if is_windows else 'tgz'
    archive_name = 'apple2e-{}-{}-{}.{}'.format(version, os_name, arch, ext)

    release_archive = base_env.Command(
        archive_name,
        [],
        Action(create_release_archive, 'Creating release archive $TARGET'),
    )
    base_env.Depends(release_archive, staged_all)
    base_env.AlwaysBuild(release_archive)
    Alias('release', release_archive)

Alias('all', all_targets)
Default(all_targets)
