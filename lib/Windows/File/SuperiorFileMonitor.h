#pragma once
#include "../../Util/Time/TscTime.h"
#include "StaticFileMonitor.h"
template<class Monitor>
struct SuperiorFileMonitor
{
	enum class Status: u8{ no_access, modified, not_modified, pending };
private:
	Monitor m_monitor;
	TimePoint m_last_change{};
	Status m_status{ Status::no_access };
	DynamicArray<u8> m_bytes;
public:
	INLINE SuperiorFileMonitor(auto&&...args)noexcept: m_monitor{ FWD(args)... } {}
	INLINE decltype(auto) init(auto&&...args)noexcept requires requires{ m_monitor.init(FWD(args)...); }{ return m_monitor.init(FWD(args)...); }
	INLINE decltype(auto) path()const noexcept requires requires{ m_monitor.path(); } { return m_monitor.path(); }
	INLINE const DynamicArray<u8>& bytes()const noexcept{ return m_bytes; }
	void ignore()noexcept
	{
		switch(m_monitor.update())
		{
			case Monitor::Status::no_access:
			{
				if (m_status != Status::no_access)
				{
					m_last_change = TimePoint::now();
					m_status = Status::no_access;
				}
				break;
			}
			case Monitor::Status::modified:
			{		
				Opt<DynamicArray<u8>> chars{ readFile(m_monitor.path()) };
				if (!chars) [[unlikely]]
				{
					m_last_change = TimePoint::now();
					m_status = Status::no_access;
				}
				else
				{
					m_bytes = MOV(*chars);
					m_status = Status::not_modified;
				}
				break;
			}
			case Monitor::Status::not_modified:break;
			default:UNREACHABLE;
		}
	}
	Status update(TimePointDiff timeout)noexcept
	{
		if (Status::modified == m_status) m_status = Status::not_modified;
		switch(m_monitor.update())
		{
			case Monitor::Status::no_access:
			{
				if (m_status != Status::no_access)
				{
					m_last_change = TimePoint::now();
					m_status = Status::no_access;
				}
				return Status::no_access;
			}
			case Monitor::Status::modified:
			{
				m_last_change = TimePoint::now();
				m_status = Status::pending;
				break;
			}
			case Monitor::Status::not_modified:break;
			default:UNREACHABLE;
		}
		if (Status::pending != m_status)
			return m_status;
		Opt<DynamicArray<u8>> chars{ readFile(m_monitor.path()) };
		if (!chars) [[unlikely]]
			return (m_status = Status::no_access);
		else if (chars->empty())
		{
			if (TimePoint::now() - m_last_change <= timeout)
				return Status::pending;
			else
			{
				m_bytes.clear();
				return (m_status = Status::modified);
			}
		}
		else if (*chars == m_bytes)
			return (m_status = Status::not_modified);
		else
		{
			m_bytes = MOV(*chars);
			return (m_status = Status::modified);
		}
	}
};