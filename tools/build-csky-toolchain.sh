#!/bin/bash
# Builds the csky-elf cross compiler for the DM-32 (HR_C7000, C-SKY CK803S) from GitHub copies of the sources.
set -ex
T=$HOME/tc; S=$T/src; P=$T/csky-elf; H=$T/host
export PATH=$P/bin:$H/bin:$PATH MAKEINFO=true
J=2
cd $S
# flex (binutils from git needs it), from flex's own release tarball
if [ ! -x $H/bin/flex ]; then
  rm -rf flex-2.6.4 && tar xf flex-2.6.4.tar.gz && cd flex-2.6.4
  ./configure --prefix=$H --disable-nls >/dev/null && make -j$J >/dev/null && make install >/dev/null; cd $S
fi
# math libraries for GCC, built in its tree
for d in mpfr mpc; do [ -f $d/configure ] || (cd $d && autoreconf -fi >/dev/null 2>&1 || autoreconf -fi); done
[ -d gcc ] || git clone -q --depth 1 -b releases/gcc-14.2.0 https://github.com/gcc-mirror/gcc gcc
rm -f gcc/gmp gcc/mpfr gcc/mpc
if [ ! -f $H/lib/libmpc.a ]; then
  for d in GMP mpfr mpc; do
    mkdir -p b-$d && cd b-$d
    case $d in GMP) ../$d/configure --prefix=$H --disable-shared --enable-static >/dev/null;;
               *) ../$d/configure --prefix=$H --disable-shared --enable-static --with-gmp=$H --with-mpfr=$H >/dev/null;; esac
    make -j$J MAKEINFO=true >/dev/null && make install MAKEINFO=true >/dev/null; cd $S
  done
fi
[ -d binutils ] || git clone -q --depth 1 -b binutils-2_45-branch https://github.com/c-sky/binutils-gdb binutils
[ -d newlib ] || git clone -q --depth 1 -b newlib-4.4.0 https://github.com/mirror/newlib-cygwin newlib
# binutils
if [ ! -x $P/bin/csky-elf-as ]; then
  mkdir -p b-binutils && cd b-binutils
  ../binutils/configure --target=csky-elf --prefix=$P --disable-nls --disable-werror --disable-gdb --disable-gdbserver \
    --disable-sim --disable-gprofng --disable-readline --disable-libdecnumber --without-zstd
  make -j$J MAKEINFO=true && make install-strip MAKEINFO=true; cd $S
fi
# gcc (C only) and libgcc
if [ ! -x $P/bin/csky-elf-gcc ]; then
  mkdir -p b-gcc && cd b-gcc
  ../gcc/configure --target=csky-elf --prefix=$P --enable-languages=c --with-cpu=ck803s --with-float=soft \
    --disable-multilib --without-headers --with-newlib --disable-nls --disable-shared --disable-threads \
    --disable-libssp --disable-libquadmath --disable-libgomp --disable-libatomic --disable-bootstrap \
    --with-gmp=$H --with-mpfr=$H --with-mpc=$H
  make -j$J MAKEINFO=true all-gcc all-target-libgcc && make MAKEINFO=true install-strip-gcc install-target-libgcc; cd $S
fi
# newlib (nano)
if [ ! -f $P/csky-elf/lib/libc.a ]; then
  mkdir -p b-newlib && cd b-newlib
  ../newlib/configure --target=csky-elf --prefix=$P --disable-multilib --enable-newlib-nano-malloc \
    --disable-newlib-supplied-syscalls --enable-newlib-reent-small --disable-nls --disable-libgloss \
    CFLAGS_FOR_TARGET="-mcpu=ck803s -O2 -g -Wno-error=implicit-function-declaration"
  make -j$J MAKEINFO=true all-target-newlib && make MAKEINFO=true install-target-newlib; cd $S
fi
csky-elf-gcc --version | head -1
echo TOOLCHAIN_DONE
