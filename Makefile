all:
	gcc server.c -o server.exe -lws2_32 -ladvapi32
	wix build Package.wxs -o "Quick Serve Setup.msi"