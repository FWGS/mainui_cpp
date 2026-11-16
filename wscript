#! /usr/bin/env python
# encoding: utf-8
# a1batross, mittorn, 2018

from waflib import Logs, Configure
import os

top = '.'

def options(opt):
	return

def configure(conf):
	conf.load('fwgslib cxx11')
	conf.env.append_unique('DEFINES', 'STDINT_H=<cstdint>')

	if not conf.check_std('cxx11'):
		conf.define('MY_COMPILER_SUCKS', 1)

	if conf.env.DEST_OS in ['android', 'darwin', 'nswitch', 'psvita', 'ps4', 'emscripten'] or conf.env.MAGX:
		conf.options.USE_STBTT = True

	conf.define('MAINUI_USE_CUSTOM_FONT_RENDER', 1)

	nortti = {
		'msvc': ['/GR-'],
		'default': ['-fno-rtti']
	}

	conf.env.append_unique('CXXFLAGS', conf.get_flags_by_compiler(nortti, conf.env.COMPILER_CC))

	conf.define_cond('MAINUI_USE_STB', conf.options.USE_STBTT)

	if conf.env.DEST_OS in ['android', 'psp']:
		conf.env.append_unique('CXXFLAGS', '-fno-exceptions')

def build(bld):
	source = bld.path.ant_glob([
		'*.cpp',
		'miniutl/*.cpp',
		'font/*.cpp',
		'menus/*.cpp',
		'menus/dynamic/*.cpp',
		'model/*.cpp',
		'controls/*.cpp'
	])

	includes = [
		'.',
		'miniutl/',
		'font/',
		'controls/',
		'menus/',
		'model/',
		'sdk_includes/common',
		'sdk_includes/engine',
		'sdk_includes/public',
		'sdk_includes/pm_shared'
	]

	bld.shlib(
		source   = source,
		target   = 'menu',
		includes = includes,
		use      = 'werror USER32 yy_thunks',
		install_path = bld.env.LIBDIR,
		cmake_skip = True
	)
