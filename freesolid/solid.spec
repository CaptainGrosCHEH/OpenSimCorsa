# type "rpm -ba solid.spec" to create the package
Summary: 3D collision detection library
Name: solid
Version: 2.1.0
Release: 1
Copyright: LGPL
Group: X11/Applications/Scientific
Source: solid-2.1.0.tar.gz
URL: http://solid.sourceforge.net
Distribution: RedHat 7.1
Vendor: Gino van den Bergen <gino@dtecta.com>
Packager: Olivier Michel <Olivier.Michel@cyberbotics.com>
Prefix: /usr

%description
SOLID is a library for collision detection of three-dimensional objects undergoing rigid motion and deformation. SOLID is designed to be used in interactive 3D graphics applications, and is especially suited for collision detection of objects and worlds described in VRML.

%prep
rm -rf $RPM_BUILD_DIR/solid-2.1.0
gzip -dc $RPM_SOURCE_DIR/solid-2.1.0.tar.gz | tar xvf -

%build
cd $RPM_BUILD_DIR/solid-2.1.0
make linux
strip lib/libsolid.so.2.1.0

%install
cp -f $RPM_BUILD_DIR/solid-2.1.0/lib/libsolid.so.2.1.0 /usr/lib/libsolid.so.2.1.0
ln -s libsolid.so.2.1.0 /usr/lib/libsolid.so
mkdir -p /usr/include/SOLID
cp -f $RPM_BUILD_DIR/solid-2.1.0/include/SOLID/solid.h /usr/include/SOLID/solid.h

%files
/usr/lib/libsolid.so
/usr/lib/libsolid.so.2.1.0
/usr/include/SOLID/solid.h

%post

%postun
