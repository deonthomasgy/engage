MAINTAINERCLEANFILES = Makefile.in

filesdir = $(datadir)
files_DATA = engage.edj

EXTRA_DIST = engage.edc bg.png status.png itask_im0.png itask_im1.png \
             itask_im2.png itask_im3.png itask_im4.png itask_im5.png itask_im6.png

engage.edj: $(EXTRA_DIST)
	$(EDJE_CC) -id $(srcdir) -fd $(srcdir) $< $@

CLEANFILES = engage.edj
