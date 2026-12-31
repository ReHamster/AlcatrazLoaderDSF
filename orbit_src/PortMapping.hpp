#pragma once

#include "pch.h"

#include <comdef.h>
#include <upnp.h>

#include <initializer_list>

#pragma comment(lib, "ws2_32.lib")

namespace AlcatrazUplayR2
{
	_COM_SMARTPTR_TYPEDEF(IUPnPDeviceFinder, __uuidof(IUPnPDeviceFinder));
	_COM_SMARTPTR_TYPEDEF(IUPnPDevices, __uuidof(IUPnPDevices));
	_COM_SMARTPTR_TYPEDEF(IUPnPDevice, __uuidof(IUPnPDevice));
	_COM_SMARTPTR_TYPEDEF(IUPnPDeviceDocumentAccess, __uuidof(IUPnPDeviceDocumentAccess));
	_COM_SMARTPTR_TYPEDEF(IUPnPServices, __uuidof(IUPnPServices));
	_COM_SMARTPTR_TYPEDEF(IUPnPService, __uuidof(IUPnPService));
	_COM_SMARTPTR_TYPEDEF(IEnumVARIANT, __uuidof(IEnumVARIANT));

	// Opens the UDP port of the game in a home router with UPnP, so players do not have to set up port forwarding.
	class PortMapping
	{
	public:
		static void Open(unsigned short port)
		{
			if (s_thread)
				return;

			s_closeEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);
			s_thread = CreateThread(nullptr, 0, Thread, (void*)(size_t)port, 0, nullptr);
		}

		// The router remembers an open port, so close it when the game exits
		static void Close()
		{
			if (!s_isOpen)
				return;

			SetEvent(s_closeEvent);
			WaitForSingleObject(s_thread, 2000);
		}

	private:
		static DWORD WINAPI Thread(void* arg)
		{
			CoInitializeEx(nullptr, COINIT_MULTITHREADED);
			try
			{
				Run((unsigned short)(size_t)arg);
			}
			catch (const _com_error&)
			{
			}
			CoUninitialize();
			return 0;
		}

		static void Run(unsigned short port)
		{
			_bstr_t localAddress;
			IUPnPServicePtr router;

			// one search takes 9 seconds, the first one often misses the answer and the next one gets it
			for (int i = 0; i < 6 && !router; i++)
				router = FindRouter(i & 2 ? L"urn:schemas-upnp-org:service:WANPPPConnection:1" : L"urn:schemas-upnp-org:service:WANIPConnection:1", localAddress);

			if (!router)
				return;

			// remote host, external port, protocol, internal port, address and state, description, lease time (no limit)
			if (FAILED(Invoke(router, L"AddPortMapping", { L"", port, L"UDP", port, localAddress, true, L"Driver San Francisco", 0ul })))
				return;

			s_isOpen = true;
			WaitForSingleObject(s_closeEvent, INFINITE);
			Invoke(router, L"DeletePortMapping", { L"", port, L"UDP" });
		}

		static IUPnPServicePtr FindRouter(const wchar_t* serviceType, _bstr_t& localAddress)
		{
			IUPnPDeviceFinderPtr finder(__uuidof(UPnPDeviceFinder));
			IUPnPDevicesPtr devices;
			_com_util::CheckError(finder->FindByType(_bstr_t(serviceType), 0, &devices));

			IUnknownPtr list;
			_com_util::CheckError(devices->get__NewEnum(&list));

			_variant_t item;
			for (IEnumVARIANTPtr it(list); it->Next(1, &item, nullptr) == S_OK; item.Clear())
			{
				IUPnPDevicePtr device(item);
				IUPnPServicesPtr services;
				_com_util::CheckError(device->get_Services(&services));

				IUnknownPtr serviceList;
				_com_util::CheckError(services->get__NewEnum(&serviceList));

				_variant_t serviceItem;
				for (IEnumVARIANTPtr serviceIt(serviceList); serviceIt->Next(1, &serviceItem, nullptr) == S_OK; serviceItem.Clear())
				{
					IUPnPServicePtr service(serviceItem);
					_bstr_t type;
					service->get_ServiceTypeIdentifier(type.GetAddress());

					if (type == _bstr_t(serviceType) && GetLocalAddress(device, localAddress))
						return service;
				}
			}

			return nullptr;
		}

		// Address of this PC in the network of the router, there may be other networks like VPN
		static bool GetLocalAddress(IUPnPDevicePtr device, _bstr_t& localAddress)
		{
			_bstr_t url;
			IUPnPDeviceDocumentAccessPtr document(device);
			document->GetDocumentURL(url.GetAddress());

			unsigned int ip[4];
			if (!url || sscanf_s(url, "http://%u.%u.%u.%u", &ip[0], &ip[1], &ip[2], &ip[3]) != 4)
				return false;

			sockaddr_in address = {};
			address.sin_family = AF_INET;
			address.sin_port = htons(1900);
			address.sin_addr.s_addr = htonl(ip[0] << 24 | ip[1] << 16 | ip[2] << 8 | ip[3]);

			// connecting an UDP socket sends nothing, it only selects the network
			int size = sizeof(address);
			const SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);
			const bool found = connect(s, (sockaddr*)&address, size) == 0 && getsockname(s, (sockaddr*)&address, &size) == 0;
			closesocket(s);

			localAddress = inet_ntoa(address.sin_addr);
			return found;
		}

		static HRESULT Invoke(IUPnPServicePtr service, const wchar_t* action, std::initializer_list<_variant_t> args)
		{
			_variant_t in, out, result;
			in.parray = SafeArrayCreateVector(VT_VARIANT, 0, args.size());
			in.vt = VT_ARRAY | VT_VARIANT;

			long i = 0;
			for (const _variant_t& arg : args)
			{
				SafeArrayPutElement(in.parray, &i, (void*)&arg);
				i++;
			}

			return service->InvokeAction(_bstr_t(action), in, &out, &result);
		}

		static HANDLE s_thread;
		static HANDLE s_closeEvent;
		static volatile bool s_isOpen;
	};

	__declspec(selectany) HANDLE PortMapping::s_thread = nullptr;
	__declspec(selectany) HANDLE PortMapping::s_closeEvent = nullptr;
	__declspec(selectany) volatile bool PortMapping::s_isOpen = false;
}
