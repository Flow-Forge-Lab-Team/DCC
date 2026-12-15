#pragma once

#include "ChapterCheckpoint.h"
#include <filesystem>
#include <fstream>

// One local slot. The engine supplies a per-user directory (or an isolated
// exercise directory) and a unique staging name on the same filesystem.
class ChapterSlot
{
public:
    enum class State { Disabled, Empty, Ready, Damaged, Unsupported, Unreadable };
    enum class Notice { None, Saved, Failed };
    State Status = State::Disabled;
    Notice Message = Notice::None;
    bool ConfirmNew = false;

    bool Writable() const { return Status==State::Ready || Status==State::Empty; }
    void Open(const std::filesystem::path& Directory, const std::string& Session)
    {
        File = Directory / "opening.sav";
        Stage = Directory / (Session + ".tmp");
        Status = Read(File, Record);
    }

    // Consume title input here, including the resume press. A second, distinct
    // New Game press authorizes replacement at the next safe checkpoint.
    void Advance(QuietNight& N, SnowRescue& R, double Dt, QuietNight::Input I)
    {
        if (N.Scene==QuietNight::Prologue && Status==State::Ready)
        {
            if (I.Retry) ConfirmNew=false;
            else if (I.Use)
            {
                if (!ConfirmNew) ChapterCheckpoint::Restore(Record,N,R);
                ConfirmNew=false;
            }
            else if (I.Alt)
            {
                if (ConfirmNew)
                {
                    ConfirmNew=false;
                    N.Advance(R,Dt,{0,0,true});
                }
                else ConfirmNew=true;
            }
            if (N.Scene==QuietNight::Prologue) N.Advance(R,Dt,{});
            return;
        }
        N.Advance(R,Dt,I);
    }

    void Save(const QuietNight& N, bool Manual)
    {
        if (!Writable()) return;
        const auto Next = ChapterCheckpoint::Capture(N);
        if (!Next || (!Manual && Next==LastAttempt)) return;
        LastAttempt=Next;
        const auto Text = Next->Write();
        if (!Manual && Text==Record) return;
        if (!Replace(Text))
        {
            Message=Notice::Failed;
            return;
        }
        Record=Text;
        Status=State::Ready;
        Message=Manual ? Notice::Saved : Notice::None;
    }

private:
    std::filesystem::path File, Stage;
    std::string Record;
    std::optional<ChapterCheckpoint> LastAttempt;

    static State Read(const std::filesystem::path& Path, std::string& Text)
    {
        namespace fs = std::filesystem;
        std::error_code Error;
        const auto Info=fs::symlink_status(Path,Error);
        if (Info.type()==fs::file_type::not_found) return State::Empty;
        if (Error || !fs::is_regular_file(Info)) return State::Unreadable;
        std::ifstream In(Path,std::ios::binary);
        char Bytes[ChapterCheckpoint::MaxBytes+1];
        In.read(Bytes,sizeof Bytes);
        if (In.bad() || (!In && !In.eof())) return State::Unreadable;
        Text.assign(Bytes,static_cast<std::size_t>(In.gcount()));
        ChapterCheckpoint C;
        switch (ChapterCheckpoint::Read(Text,C))
        {
        case CheckpointError::None: return State::Ready;
        case CheckpointError::Unsupported: return State::Unsupported;
        default: return State::Damaged;
        }
    }

    bool Replace(const std::string& Text)
    {
        namespace fs = std::filesystem;
        std::error_code Error;
        fs::create_directories(File.parent_path(),Error);
        if (Error) return false;
        std::ofstream Out(Stage,std::ios::binary);
        if (!Out) return false;
        Out.write(Text.data(),Text.size());
        Out.close();
        // Check the staged bytes and refuse to clobber a record changed or
        // damaged on disk since launch. Never delete the old file first.
        std::string Staged, Current;
        if (Out && Read(Stage,Staged)==State::Ready && Staged==Text &&
            Read(File,Current)==Status && Current==Record)
        {
            fs::rename(Stage,File,Error);
            if (!Error) return true;
        }
        fs::remove(Stage,Error);
        return false;
    }
};
