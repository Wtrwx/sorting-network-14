CXX ?= c++
CXXFLAGS ?= -std=c++20 -O3
PYTHON ?= python3
JOBS ?= 1
B = build
D = build/ports
PORT_HEADERS = ports/state.hpp ports/feasibility.hpp ports/generator.hpp net.hpp

.PHONY: check p009 small samples ports four-ports four-ports-examples four-ports-rebuild
check: p009 small
p009:
	$(PYTHON) verify.py 14 seeds/14_51_10.txt
	$(PYTHON) check_proof.py proofs/prefix26.gz seeds/14_51_10.txt 14 26 25
small:
	$(PYTHON) extensions/check_small.py
$(B) $(D):
	mkdir -p $@
$(B)/minors: extensions/minors.cpp net.hpp | $(B)
	$(CXX) $(CXXFLAGS) $< -o $@
$(B)/census: extensions/census.cpp extensions/minors.cpp net.hpp | $(B)
	$(CXX) $(CXXFLAGS) $< -o $@
samples: $(B)/minors $(B)/census
	$(PYTHON) extensions/check_samples.py
	gzip -dc extensions/sample13.txt.gz | $(B)/minors 13 6 >$(B)/escape45
	gzip -dc extensions/sample46.txt.gz | $(B)/minors 13 5 >$(B)/escape46
	test ! -s $(B)/escape45 && test ! -s $(B)/escape46
	gzip -dc extensions/sample13.txt.gz | $(B)/census 13 7 6 >$(B)/intermediate.txt
	$(PYTHON) extensions/reduce.py $(B)/intermediate.txt >$(B)/cores7.txt
	cmp extensions/cores7.txt $(B)/cores7.txt
	$(PYTHON) extensions/check_small.py
$(D)/%: ports/%.cpp $(PORT_HEADERS) | $(D)
	$(CXX) $(CXXFLAGS) $< -o $@
ports: $(D)/pure $(D)/extra $(D)/prices
	set -e; for t in 13 15 23 26 33 35 45 46 53 55 63 66 73 75; do \
	  echo "Case $$t"; \
	  $(D)/pure $${t%?} $${t#?} >$(D)/pure_$$t; \
	  $(D)/extra $${t%?} $${t#?} >$(D)/extra_$$t; \
	done
	$(PYTHON) ports/check_first_port.py
	cat $(D)/pure_?? $(D)/extra_?? | $(D)/prices >$(D)/escape3
	test ! -s $(D)/escape3

four-ports:
	CXX="$(CXX)" $(PYTHON) four-ports/verify.py -j $(JOBS)
four-ports-examples:
	$(PYTHON) four-ports/rank.py
	$(PYTHON) four-ports/candidates.py
four-ports-rebuild:
	CXX="$(CXX)" $(PYTHON) four-ports/rebuild.py

.PHONY: packing six-pairs six-pairs-check
packing:
	$(PYTHON) packing/check.py

SP = six-pairs
SD = build/six-pairs
SH = $(SP)/suture.hpp $(SP)/many.hpp $(SP)/single.hpp net.hpp
$(SD):
	mkdir -p $@
$(SD)/minimal: $(SP)/minimal.cpp small-sorters/cost.hpp net.hpp | $(SD)
	$(CXX) $(CXXFLAGS) $< -o $@
$(SD)/boxes: $(SP)/boxes.cpp $(SP)/splice.hpp $(SP)/cut.cpp net.hpp | $(SD)
	$(CXX) $(CXXFLAGS) -DSORTMIN $< -o $@
$(SD)/cover: $(SP)/cover.cpp $(SP)/critical.cpp $(SH) | $(SD)
	$(CXX) $(CXXFLAGS) $< -o $@
$(SD)/lift: $(SP)/fiber.cpp $(SP)/fiber.hpp $(SH) | $(SD)
	$(CXX) $(CXXFLAGS) -DRESTRICT_EARLY -DVERIFY_EVERY_PAIRING $< -o $@
$(SD)/ordered: $(SP)/fiber.cpp $(SP)/fiber.hpp $(SP)/order.inc $(SH) | $(SD)
	$(CXX) $(CXXFLAGS) -DRESTRICT_EARLY -DVERIFY_EVERY_PAIRING -DORDERED $< -o $@
six-pairs: $(SD)/minimal $(SD)/boxes $(SD)/cover $(SD)/ordered
	$(PYTHON) packing/check.py 7 8
	$(PYTHON) $(SP)/check.py
six-pairs-check: $(SD)/ordered $(SD)/lift
	$(PYTHON) $(SP)/check.py --terminal
