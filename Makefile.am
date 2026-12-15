ACLOCAL_AMFLAGS = -I m4
MAINTAINERCLEANFILES = Makefile.in aclocal.m4 config.guess config.h.in \
		       config.sub configure depcomp install-sh ltmain.sh \
		       missing module.desktop config.rpath mkinstalldirs

SUBDIRS = src data po

filesdir = $(datadir)
files_DATA = module_icon.png module.desktop e-module-ng.edj

EXTRA_DIST = module.desktop.in \
	     module_icon.png \
	     e-module-ng.edc \
	     e_modules-engage.spec

e-module-ng.edj: e-module-ng.edc module_icon.png
	$(EDJE_CC) -id $(top_srcdir) $< $@

CLEANFILES = e-module-ng.edj
