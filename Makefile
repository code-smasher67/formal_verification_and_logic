# Top-level Makefile forwarding targets to PartA
.PHONY: all run test bench docs clean

all:
	$(MAKE) -C PartA all

run:
	$(MAKE) -C PartA run

test:
	$(MAKE) -C PartA test

bench:
	$(MAKE) -C PartA bench

docs:
	$(MAKE) -C PartA docs

clean:
	$(MAKE) -C PartA clean
