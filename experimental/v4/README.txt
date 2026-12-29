EXPERIMENTAL ONLY — NOT THE DEFAULT FIRMWARE.
This is the historical polling-override investigation. The original owner chose to stay on V3 because normal 1000 Hz operation was working and original settings behavior was inconsistent even before patching.
build.py recreates the two-byte candidate only from the exact known matched V3 application; it never accesses a device. No candidate or manufacturer's firmware binary is distributed. The candidate skips a polling override at app offset 0x5EA3; the physical purpose of the pins remains unverified. No DPI repair is included.
The generated rollback is the supplied original matched V3 application, not necessarily fresh device settings. Do not treat either output as a routine update. V4 has not been hardware tested.
