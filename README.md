# numactl and libnuma

![build test](https://github.com/numactl/numactl/workflows/Makefile%20CI/badge.svg)

Simple Linux NUMA policy support. It consists of a numactl program to run other
programs with a specific NUMA policy and a libnuma shared library ("NUMA API")
to set NUMA policy in applications.

NUMA policy is used to set memory and CPU affinity for Linux programs on systems
with multiple NUMA nodes.

In addition there are various test and utility programs, like `numastat` to
display NUMA allocation statistics and `memhog` to test NUMA allocation.

The libnuma binary interface is binary compatible.  Incompatible changes will use new
symbol version numbers.

# How to build and install

The easiest way is to install the package from your distribution.

Otherwise:

    git clone https://github.com/numactl/numactl
    cd numactl
    ./autogen.sh
    make -j $(nproc)
    sudo make install

# Testing

Run ``make check`` to run the test suite. It requires a system with at least
two numa nodes and it should be unloaded.

# License, Copyrights, Acknowledgements

`numactl` and the demo programs are under the GNU General Public License, v.2.

`libnuma` is under the GNU Lesser General Public License, v2.1.

The manpages are under the same license as the Linux manpages (see the files.)

`numademo` links with a library derived from the C version of STREAM by John D.
McCalpin and Joe R. Zagar for one sub benchmark. See `stream_lib.c` for the
license. In particular when you publish `numademo` output you might need to pay
attention there or filter out the STREAM results.

It also uses a public domain Mersenne Twister implementation from Michael
Brundage.

Version 2.0.10-rc2: (C)2014 SGI

# Authors

Andi Kleen

Version 2.0.0 by Cliff Wickman (`cpw@sgi.com`), Christoph Lameter
(`clameter@sgi.com`) and Lee Schermerhorn (`lee.schermerhorn@hp.com`).

Version 2.0.16+ by Andi Kleen and Luo Chunsheng, as well as various contributors.

