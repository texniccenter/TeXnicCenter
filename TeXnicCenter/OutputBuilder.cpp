/********************************************************************
 *
 * This file is part of the TeXnicCenter-system
 *
 * Copyright (C) 1999-2000 Sven Wiegand
 * Copyright (C) 2000-$CurrentYear$ ToolsCenter
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 *
 * If you have further questions or if you want to support
 * further TeXnicCenter development, visit the TeXnicCenter-homepage
 *
 *    http://www.ToolsCenter.org
 *
 *********************************************************************/

/********************************************************************
 *
 * $Id$
 *
 ********************************************************************/

#include "stdafx.h"
#include "resource.h"
#include "BibTeXOutputFilter.h"
#include "LatexOutputFilter.h"
#include "MainFrm.h"
#include "OutputBuilder.h"
#include "OutputFilter.h"
#include "OutputView.h"
#include "OutputDoc.h"
#include "process.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

//-------------------------------------------------------------------
// class COutputBuilder
//-------------------------------------------------------------------

COutputBuilder::COutputBuilder()
		: CWorkerThread(FALSE)
		,m_pView(NULL)
		,m_pProfile(NULL)
		,m_hCurrentProcess(NULL)
		,m_bCancel(FALSE)
{
}


COutputBuilder::~COutputBuilder()
{
	//The thread does not close its handle, see Create().
	if (m_hThread != INVALID_HANDLE_VALUE) CloseHandle();
}


BOOL COutputBuilder::Create(int nMode,
                            COutputDoc* pDoc, COutputView* pView,
                            const CPlaceholderInfo& PInfo,
                            BOOL bRunBibTex,BOOL bRunMakeIndex,
                            int nPriority /*= THREAD_PRIORITY_BELOW_NORMAL*/)
{
	// never touch the attributes of a running build
	if (IsStillRunning()) return FALSE;

	// release handle of the previous thread
	if (m_hThread != INVALID_HANDLE_VALUE) CloseHandle();

	// reset this before the thread starts, otherwise we could lose an early cancel
	m_bCancel = FALSE;
	m_hCurrentProcess = NULL;

	m_nMode = nMode;

	m_pDoc = pDoc;
	m_pView = pView;
	m_PInfo = PInfo;
	m_bRunBibTex = bRunBibTex;
	m_bRunMakeIndex = bRunMakeIndex;

	// get current build profile
	m_pProfile = CProfileMap::GetInstance()->GetActiveProfile();
	if (!m_pProfile)
		return FALSE;

	//Clear previous errors, warnings, bad boxes, etc.
	if (m_pDoc)
	{
		if (m_nMode == modeBuildPreview)
		{
			m_pDoc->ClearPreviewMessages();
		}
		else
		{
			m_pDoc->ClearBuildMessages();
		}
	}

	// initialize output view
	if (m_pView)
	{
		CString strMsg;
		strMsg.Format(STE_LATEX_START, (LPCTSTR)CProfileMap::GetInstance()->GetActiveProfileKey());
		m_pView->AddLine(strMsg);
	}

	// initialize attributes
	m_strLatexResult.Empty();

	// we close the handle ourselves, since CancelAndWait() needs it until the thread has ended
	return CWorkerThread::Create(FALSE, nPriority);
}

BOOL COutputBuilder::BuildAll(COutputDoc* pDoc, COutputView* pView,
							  const CPlaceholderInfo& PInfo,
							  BOOL bRunBibTex, BOOL bRunMakeIndex,
							  int nPriority /*= THREA_PRIORITY_BELOW_NORMAL*/)
{
	return Create(modeBuildAll, pDoc, pView, PInfo, bRunBibTex, bRunMakeIndex, nPriority);
}

BOOL COutputBuilder::RunBibTex(COutputDoc* pDoc, COutputView* pView,
							   const CPlaceholderInfo& PInfo,
							   int nPriority /*= THREAD_PRIORITY_BELOW_NORMAL*/)
{
	return Create(modeRunBibTexOnly, pDoc, pView, PInfo, TRUE, FALSE, nPriority);
}

BOOL COutputBuilder::RunMakeIndex(COutputDoc* pDoc, COutputView* pView,
								  const CPlaceholderInfo& PInfo,
								  int nPriority /*= THREAD_PRIORITY_BELOW_NORMAL*/)
{
	return Create(modeRunMakeIndexOnly, pDoc, pView, PInfo, FALSE, TRUE, nPriority);
}

BOOL COutputBuilder::BuildPreview(COutputDoc* pDoc, COutputView* pView, const CPlaceholderInfo& PInfo, int nPriority)
{
	return Create(modeBuildPreview, pDoc, pView, PInfo, FALSE, FALSE, nPriority);
}

BOOL COutputBuilder::CancelExecution()
{
	m_bCancel = true;
	if (!m_hCurrentProcess) return FALSE;
	return ::TerminateProcess(m_hCurrentProcess, ~0U);
}


bool COutputBuilder::CancelAndWait(const DWORD Timeout /*= 10000*/)
{
	const ULONGLONG StartTime = ::GetTickCount64();

	while (IsStillRunning())
	{
		if (::GetTickCount64() - StartTime >= Timeout)
		{
			TRACE0("Build thread did not finish in time after cancelling\n");
			return false;
		}

		//We cancel repeatedly, since the thread may have been just about to start
		// a process when we tried the last time.
		CancelExecution();

		//Wait for the end of the thread, or for a message sent by one of the threads.
		::MsgWaitForMultipleObjectsEx(1, &m_hThread, 50, QS_SENDMESSAGE, MWMO_INPUTAVAILABLE);

		//This handles sent messages only. User input and posted messages stay in the queue,
		// so nobody can start a new build while we are waiting.
		MSG Msg;
		::PeekMessage(&Msg, NULL, 0, 0, PM_NOREMOVE | PM_QS_SENDMESSAGE);
	}

	return true;
}


UINT COutputBuilder::Run()
{
	m_strLatexResult.Empty();
	bibtex_result_.Empty();
	current_process_name_.Empty();

	// valid profile available?
	if (!m_pProfile)
		return ~0U;

	// run preprocessors
	if (m_nMode == modeBuildAll)
	{
		if (!RunPreProcessors() || m_bCancel)
			return ~0U;
	}

	// run (La)TeX-compiler
	if (m_nMode == modeBuildAll)
	{
		if (!RunLatex() || m_bCancel)
			return ~0U;
	}

	// run BibTeX
	if (m_nMode == modeBuildAll || m_nMode == modeRunBibTexOnly)
	{
		if (!RunBibTex() || m_bCancel)
			return ~0U;
	}

	// run MakeIndex
	if (m_nMode == modeBuildAll || m_nMode == modeRunMakeIndexOnly)
	{
		if (!RunMakeIndex() || m_bCancel)
			return ~0U;
	}

	// run postprocessors
	if (m_nMode == modeBuildAll)
	{
		if (!RunPostProcessors() || m_bCancel)
			return ~0U;
	}

	// build preview
	if (m_nMode == modeBuildPreview)
	{
		if (!RunPreviewProcessors() || m_bCancel)
			return ~0U;
	}

	return 0;
}

UINT COutputBuilder::OnTerminate(UINT unExitCode)
{
	UINT retval(unExitCode);

	//Add a line to the end of the output
	if (m_bCancel)
	{
		if (m_pView)
		{
			m_pView->AddLine(_T(""));
			m_pView->AddLine(CString((LPCTSTR)STE_LATEX_CANCELED));
		}

		//The exit code is a wild number. In case we have been cancelled, we set it to 1,
		//then the rest of the code can act accordingly, in particular,
		//the messages that shall be sent.
		unExitCode = 1;

		retval = ~0U;
	}
	else
	{
		//Add lines to the output view for the user to see how the run went.
		if (m_pView && (!m_strLatexResult.IsEmpty() || !bibtex_result_.IsEmpty()))
		{
			m_pView->AddLine(_T(""));

			if (!m_strLatexResult.IsEmpty())
				m_pView->AddLine(m_strLatexResult);

			if (!bibtex_result_.IsEmpty())
				m_pView->AddLine(bibtex_result_);
		}

		//Use a simple exit code for downstream code to understand
		// that the tools returned an error code.
		if (unExitCode == ~0U) unExitCode = 2;
	}

	//Call callback messages.
	// This can be stopping the progress animation, opening the PDF-viewer,
	// opening the preview tool window, and such.
	MsgsAfterTermination.SendCallbacks(unExitCode);

	return retval;
}

BOOL COutputBuilder::RunLatex()
{
	if (!m_pProfile->GetRunLatex()) return TRUE;

	CLaTeXOutputFilter filter;
	HANDLE hOutput;

	if (!filter.Create(&hOutput, m_pDoc, m_pView, FALSE)) return FALSE;

	CProcessCommand pc;
	pc.Set(m_pProfile->GetLatexPath(), m_pProfile->GetLatexArguments());
	CProcess* p = pc.Execute(hOutput, m_PInfo);

	if (!p)
	{
		::CloseHandle(hOutput);
		filter.WaitForThread();
		filter.CloseHandle();
		TCHAR systemError[100];
		::FormatMessage(
		    FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK,
		    NULL,
		    pc.GetLastError(),
		    MAKELANGID(LANG_NEUTRAL,SUBLANG_DEFAULT),// Default language
		    systemError,
		    100,
		    NULL
		);

		m_strLatexResult.Format(STE_LATEX_START_FAILED_EXT, (LPCTSTR)pc.GetExecutable(), systemError);
		return FALSE;
	}

	current_process_name_ = CPathTool::GetFileTitle(pc.GetExecutable());

	//	m_dwProcessGroupId = p->GetProcessID();
	m_hCurrentProcess = p->GetProcessHandle();
	p->WaitForProcess();
	m_hCurrentProcess = NULL;
	delete p;
	::CloseHandle(hOutput);
	filter.WaitForThread();

	DWORD dwExitCode;
	if (!filter.GetExitCode(&dwExitCode))
	{
		filter.CloseHandle();
		return TRUE;
	}

	filter.CloseHandle();
	m_strLatexResult = filter.GetResultString();
	transcriptFileName_= filter.GetTranscriptFileName();

	//Error handling
	if (m_pProfile->GetStopOnLatexError())
		//Stop on error code != 0
		return !dwExitCode;
	else
		//Stop only, if no pages of output and error code != 0
		return ((filter.GetNumberOfOutputPages() > 0) || !dwExitCode);
}

BOOL COutputBuilder::RunBibTex()
{
	if (!m_bRunBibTex || !m_pProfile->GetRunBibTex()) return TRUE;

	BibTeXOutputFilter filter;
	HANDLE hOutput;

	if (!filter.Create(&hOutput, m_pDoc, m_pView, FALSE)) return FALSE;

	CProcessCommand pc;
	pc.Set(m_pProfile->GetBibTexPath(), m_pProfile->GetBibTexArguments());
	CProcess* p = pc.Execute(hOutput, m_PInfo);

	if (!p)
	{
		::CloseHandle(hOutput);
		filter.WaitForThread();
		filter.CloseHandle();
		TCHAR systemError[100];
		::FormatMessage(
		    FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK,
		    NULL,
		    pc.GetLastError(),
		    MAKELANGID(LANG_NEUTRAL,SUBLANG_DEFAULT),// Default language
		    systemError,
		    100,
		    NULL
		);

		m_strLatexResult.Format(STE_LATEX_START_FAILED_EXT, (LPCTSTR)pc.GetExecutable(), systemError);
		return FALSE;
	}

	current_process_name_ = _T("BibTeX");

	m_hCurrentProcess = p->GetProcessHandle();
	p->WaitForProcess();
	m_hCurrentProcess = NULL;
	delete p;
	::CloseHandle(hOutput);
	filter.WaitForThread();

	DWORD dwExitCode;
	if (!filter.GetExitCode(&dwExitCode))
	{
		filter.CloseHandle();
		return TRUE;
	}

	filter.CloseHandle();
	bibtex_result_ = filter.GetResultString();

	return !dwExitCode;
}

BOOL COutputBuilder::RunMakeIndex()
{
	if (!m_bRunMakeIndex || !m_pProfile->GetRunMakeIndex())
		return TRUE;

	COutputFilter filter;
	HANDLE hOutput;
	if (!filter.Create(&hOutput, m_pDoc, m_pView, FALSE)) return FALSE;

	CProcessCommand pc;
	pc.Set(m_pProfile->GetMakeIndexPath(), m_pProfile->GetMakeIndexArguments());
	CProcess* p = pc.Execute(hOutput, m_PInfo);

	if (!p)
	{
		::CloseHandle(hOutput);
		filter.WaitForThread();
		filter.CloseHandle();
		TCHAR systemError[100];
		::FormatMessage(
		    FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK,
		    NULL,
		    pc.GetLastError(),
		    MAKELANGID(LANG_NEUTRAL,SUBLANG_DEFAULT),// Default language
		    systemError,
		    100,
		    NULL
		);

		m_strLatexResult.Format(STE_LATEX_START_FAILED_EXT, (LPCTSTR)pc.GetExecutable(), systemError);
		return FALSE;
	}

	current_process_name_ = _T("MakeIndex");

	m_hCurrentProcess = p->GetProcessHandle();
	p->WaitForProcess();
	m_hCurrentProcess = NULL;
	delete p;
	::CloseHandle(hOutput);
	filter.WaitForThread();

	DWORD dwExitCode;
	if (!filter.GetExitCode(&dwExitCode))
	{
		filter.CloseHandle();
		return TRUE;
	}

	filter.CloseHandle();
	//m_strLatexResult = filter.GetResultString();

	return !dwExitCode;
}

BOOL COutputBuilder::RunPreProcessors()
{
	COutputFilter filter;
	HANDLE hOutput;
	if (!filter.Create(&hOutput, m_pDoc, m_pView, FALSE)) return FALSE;

	CPProcessorArray &a = m_pProfile->GetPreProcessorArray();
	BOOL bResult = TRUE;

	for (int i = 0; ((i < a.GetSize()) && (!m_bCancel)); i++)
	{
		current_process_name_ = a[i].GetTitle();

		if (!a[i].Execute(m_PInfo, hOutput, &m_hCurrentProcess) || m_bCancel)
		{
			bResult = FALSE;
			break;
		}
	}

	::CloseHandle(hOutput);
	filter.WaitForThread();
	filter.CloseHandle();

	return bResult;
}

BOOL COutputBuilder::RunPostProcessors()
{
	COutputFilter filter;
	HANDLE hOutput;
	if (!filter.Create(&hOutput, m_pDoc, m_pView, FALSE)) return FALSE;

	CPProcessorArray &a = m_pProfile->GetPostProcessorArray();
	BOOL bResult = TRUE;

	for (int i = 0; ((i < a.GetSize()) && (!m_bCancel)); i++)
	{
		current_process_name_ = a[i].GetTitle();

		if (!a[i].Execute(m_PInfo, hOutput, &m_hCurrentProcess) || m_bCancel)
		{
			bResult = FALSE;
			break;
		}
	}

	::CloseHandle(hOutput);
	filter.WaitForThread();
	filter.CloseHandle();

	return bResult;
}

BOOL COutputBuilder::RunPreviewProcessors()
{
	COutputFilter filter;
	HANDLE hOutput;
	//The filter does not get the doc, since this would add errors
	// from the preview build process to the global error list.
	// TODO: An alternative is to write a new output filter that does not do that.
	// And then the COutputDoc would need extra arrays for errors from the preview.
	if (!filter.Create(&hOutput, NULL/*m_pDoc*/, m_pView, FALSE)) return FALSE;

	CPProcessorArray &a = m_pProfile->GetPreviewProcessorArray();
	BOOL bResult = TRUE;

	for (int i = 0; ((i < a.GetSize()) && (!m_bCancel)); i++)
	{
		current_process_name_ = a[i].GetTitle();
		const bool bIndividualResult = a[i].Execute(m_PInfo, hOutput, &m_hCurrentProcess);
		bResult = bResult && bIndividualResult;

		if (m_bCancel) //only cancel on user request
		{
			bResult = FALSE;
			break;
		}
	}

	::CloseHandle(hOutput);
	filter.WaitForThread();
	filter.CloseHandle();

	return bResult;
}

const CString& COutputBuilder::GetCurrentProcessName() const
{
	return current_process_name_;
}

const CString& COutputBuilder::GetTranscriptFileName() const
{
	return transcriptFileName_;
}

bool COutputBuilder::WasCancelled() const
{
    return m_bCancel;
}
