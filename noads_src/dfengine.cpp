#include <windows.h>
#include <stdio.h>

HINSTANCE gHInstance = NULL;

// Billboard image. The game opens the returned path itself
class CBillboard
{
public:
	CBillboard(const char* name) { swprintf(m_path, MAX_PATH, L"media/billboards/%hs.dds", name); }

	virtual ~CBillboard() = default;
	virtual int __stdcall GetPath(wchar_t* path, int size) { return wcscpy_s(path, size, m_path); }	// 4
	virtual void _pad8() { }
	virtual void __stdcall Update(int a0, int a1) { }	// 12
	virtual void _pad16() { }
	virtual void _pad20() { }
	virtual void _pad24() { }
	virtual void _pad28() { }
	virtual void _pad32() { }
	virtual void _pad36() { }
	virtual void _pad40() { }
	virtual void _pad44() { }
	virtual void _pad48() { }
	virtual void _pad52() { }
	virtual int __stdcall GetError() { return 0; }	// 56
	virtual void _pad60() { }
	virtual void _pad64() { }
	virtual void _pad68() { }
	virtual void _pad72() { }
	virtual void __stdcall SetBounds(float* min, float* max) { }	// 76
	virtual void __stdcall SetNormal(float* normal) { }	// 80
	virtual void __stdcall SetMatrix(float* matrix) { }	// 84
	virtual int __stdcall GetType() { return 1; }	// 88, 1 = image

	wchar_t m_path[MAX_PATH];
};

class IDummyInterface
{
public:
	virtual ~IDummyInterface() = default;
	virtual int __stdcall Initialize(int version, int* arguments) = 0;	// 4
	virtual void __stdcall Shutdown() = 0;	// 8

	virtual void __stdcall _padFunc1() { }// 12
	virtual int __stdcall CreateObject(const char* name, int a1, int* desc, CBillboard** object) = 0;	// 16
	virtual void __stdcall ReleaseObject(CBillboard* object) = 0;	// 20
	virtual void __stdcall _padFunc4(const char* arg) { }// 24
	virtual void __stdcall _padFunc5() { }// 28
	virtual void __stdcall _padFunc6() { }// 32
	virtual void __stdcall _padFunc7(const char* arg) {  }// 36
	virtual void __stdcall _padFunc8(const char* arg) { }// 40
	virtual void __stdcall _padFunc9() { }// 44
	virtual void __stdcall _padFunc10() { }// 48
	virtual void __stdcall _padFunc11() { }// 52
	virtual void __stdcall _padFunc12(int arg) {  }// 56
	virtual void __stdcall _padFunc13(int arg) {  }// 60
	virtual void __stdcall _padFunc14() { }// 64
	virtual void __stdcall _padFunc15() { }// 68
	virtual int __stdcall _padFunc16(int arg) { return 0; }// 72
	virtual void __stdcall _padFunc17() { }// 76
	virtual void __stdcall _padFunc18() { }// 80
	virtual void __stdcall _padFunc19(__int64 arg) {  }// 84
};

class CDummy : public IDummyInterface
{
public:
	~CDummy()
	{
	}

	int __stdcall Initialize(int version, int* arguments) override
	{
		printf("DFEngine game %d\n", version);
		return 0;
	};

	void __stdcall Shutdown() override
	{
		printf("DFEngine SHUTDOWN\n");
	}

	// on error the game keeps its default image
	int __stdcall CreateObject(const char* name, int a1, int* desc, CBillboard** object) override
	{
		CBillboard billboard(name);
		if (GetFileAttributesW(billboard.m_path) == INVALID_FILE_ATTRIBUTES)
			return -1;

		*object = new CBillboard(billboard);
		return 0;
	}

	void __stdcall ReleaseObject(CBillboard* object) override
	{
		delete object;
	}
};

static CDummy s_dummy;

void * __stdcall GetDFEngine()
{
	return &s_dummy;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
	switch (fdwReason)
	{
		case DLL_PROCESS_ATTACH:
		{
			gHInstance = hinstDLL;
			break;
		}
	}

	return TRUE;
}