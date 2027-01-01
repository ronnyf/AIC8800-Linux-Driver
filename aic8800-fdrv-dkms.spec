Name:           aic8800-fdrv-dkms
Version:        %{version}
Release:        %{release}%{?dist}
Summary:        AIC8800 (D80/DC/DW) USB WiFi driver - DKMS source package
License:        GPL-2.0-only
URL:            https://github.com/ronnyf/AIC8800-Linux-Driver
Source0:        AIC8800-Linux-Driver-%{version}-%{release}.tar.gz
BuildArch:      noarch
Requires:       dkms, eject
Recommends:     kernel-devel

# DKMS source only: no kernel headers are needed to build this package.
# dkms rebuilds the modules when kernel-devel is installed for a kernel.

%description
USB WiFi 6 (fullmac) driver for AIC8800 chips. Ships the DKMS source
for the aic_load_fw and aic8800_fdrv kernel modules, the AIC8800D80
firmware, and the udev rules that switch the dongle out of USB
storage mode. DKMS rebuilds the modules automatically on kernel
updates.

%prep
%setup -q -n AIC8800-Linux-Driver-%{version}-%{release}

%install
install -dm 755 %{buildroot}%{_usrsrc}/%{name}-%{version}
cp -r drivers/aic8800/aic_load_fw drivers/aic8800/aic8800_fdrv \
    %{buildroot}%{_usrsrc}/%{name}-%{version}/
install -Dm 644 drivers/aic8800/Makefile \
    %{buildroot}%{_usrsrc}/%{name}-%{version}/Makefile
install -Dm 644 dkms.conf %{buildroot}%{_usrsrc}/%{name}-%{version}/dkms.conf
sed -i "s/^PACKAGE_VERSION=.*/PACKAGE_VERSION=\"%{version}\"/" \
    %{buildroot}%{_usrsrc}/%{name}-%{version}/dkms.conf

install -dm 755 %{buildroot}%{_firmwaredir}/aic8800D80
cp -r fw/aic8800D80/* %{buildroot}%{_firmwaredir}/aic8800D80/

install -Dm 644 tools/aic.rules %{buildroot}%{_udevdir}/rules.d/aic.rules

install -Dm 644 LICENSE %{buildroot}%{_licensedir}/%{name}/LICENSE
install -Dm 644 README.md %{buildroot}%{_docdir}/%{name}/README.md

%post
dkms add -m %{name} -v %{version} 2>/dev/null || true
fail=0
for kdir in /lib/modules/*/build; do
    [ -e "$kdir" ] || continue
    dkms install -m %{name} -v %{version} -k "$(basename "$(dirname "$kdir")")" --force || fail=1
done
[ "$fail" = 0 ]

%preun
if [ $1 -eq 0 ]; then
    dkms remove -m %{name} -v %{version} --all 2>/dev/null || true
fi

%files
%{_usrsrc}/%{name}-%{version}
%{_firmwaredir}/aic8800D80
%{_udevdir}/rules.d/aic.rules
%{_licensedir}/%{name}/LICENSE
%{_docdir}/%{name}/README.md

%changelog
* Mon Dec 31 2026 Ronny F. <ronnyf@icloud.com> - %{version}-%{release}
- DKMS source package for the AIC8800 driver.
