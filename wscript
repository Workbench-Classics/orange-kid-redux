#
# This file is the default set of rules to compile a Pebble application.
#
# Feel free to customize this to your needs.
#
import os
import zipfile

top = '.'
out = 'build'


def options(ctx):
    ctx.load('pebble_sdk')


def configure(ctx):
    """
    This method is used to configure your build. ctx.load(`pebble_sdk`) automatically configures
    a build for each valid platform in `targetPlatforms`. Platform-specific configuration: add your
    change after calling ctx.load('pebble_sdk') and make sure to set the correct environment first.
    Universal configuration: add your change prior to calling ctx.load('pebble_sdk').
    """
    ctx.load('pebble_sdk')


def hide_home_folder(ctx):
    """The SDK leaves this computer's home folder, and so a username, in the source map."""
    home = os.path.expanduser('~').encode()
    for pbw in ctx.bldnode.ant_glob('*.pbw'):
        path = pbw.abspath()
        with zipfile.ZipFile(path) as bundle:
            files = [(info, bundle.read(info)) for info in bundle.infolist()]
        if not any(home in data for info, data in files if info.filename.endswith('.js.map')):
            continue
        with zipfile.ZipFile(path + '.tmp', 'w', zipfile.ZIP_DEFLATED) as bundle:
            for info, data in files:
                if info.filename.endswith('.js.map'):
                    data = data.replace(home, b'~')
                bundle.writestr(info, data)
        os.replace(path + '.tmp', path)


def build(ctx):
    ctx.add_post_fun(hide_home_folder)
    ctx.load('pebble_sdk')

    build_worker = os.path.exists('worker_src')
    binaries = []

    cached_env = ctx.env
    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.env = ctx.all_envs[platform]
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_build(source=ctx.path.ant_glob('src/c/**/*.c'), target=app_elf, bin_type='app')

        if build_worker:
            worker_elf = '{}/pebble-worker.elf'.format(ctx.env.BUILD_DIR)
            binaries.append({'platform': platform, 'app_elf': app_elf, 'worker_elf': worker_elf})
            ctx.pbl_build(source=ctx.path.ant_glob('worker_src/c/**/*.c'),
                          target=worker_elf,
                          bin_type='worker')
        else:
            binaries.append({'platform': platform, 'app_elf': app_elf})
    ctx.env = cached_env

    ctx.set_group('bundle')
    ctx.pbl_bundle(binaries=binaries,
                   js=ctx.path.ant_glob(['src/pkjs/**/*.js',
                                         'src/pkjs/**/*.json',
                                         'src/common/**/*.js']),
                   js_entry_file='src/pkjs/index.js')
