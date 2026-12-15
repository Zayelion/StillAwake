#include "SAHUD.h"
#include "SAGameMode.h"
#include "SAHouse.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

void ASAHUD::DrawPhoto(const ASAGameMode *G, float X, float Y, float Height)
{
    Rect(X - 13, Y - 13, .75f * Height + 26, Height + 26, {.83f, .79f, .67f});
    DrawTexture(G->House->CurrentPhoto, OffsetX + X * Scale, OffsetY + Y * Scale, .75f * Height * Scale,
                Height * Scale, 0, 0, 1, 1);
}

void ASAHUD::DrawPhone(const ASAGameMode *G)
{
    Rect(518, 41, 564, 818, {.16f, .17f, .15f});
    Rect(523, 46, 554, 808, {.021f, .036f, .04f});
    const ESAView View = G->View;
    Text(TEXT("Messages"), 557, 84, 23, View == ESAView::Messages ? Ink : Muted);
    Text(TEXT("Calendar"), 753, 84, 23, View == ESAView::Calendar ? Ink : Muted);
    Text(TEXT("Email"), 941, 84, 23, View == ESAView::Email ? Ink : Muted);
    Rect(557, 126, 482, 2, Accent);
    FString Title, Body;
    if (View == ESAView::Messages)
    {
        Title = TEXT("Mara");
        Body = TEXT("No new messages.");
        if (G->MessageIndex >= 0)
        {
            Title += FString::Printf(TEXT("    /    Day %d"), G->MessageIndex + 1);
            Body = G->Content.Days[G->MessageIndex].Messages;
        }
    }
    if (View == ESAView::Calendar)
    {
        Title = TEXT("Reminders");
        Body = TEXT("Sunday   Noon\nLunch with Mara");
        for (int I = 0; I < G->Story.Day; ++I)
            if (!G->Content.Days[I].Reminder.IsEmpty())
                Body += TEXT("\n\n") + G->Content.Days[I].Reminder;
    }
    if (View == ESAView::Email)
    {
        Title = TEXT("Inbox");
        Body = TEXT("No new mail.");
        for (int I = 0; I < G->Story.Day; ++I)
            if (!G->Content.Days[I].Email.IsEmpty())
                Body = G->Content.Days[I].Email;
    }
    Text(Title, 557, 155, 29, Ink, 477);
    if (View == ESAView::Messages && G->MessageIndex >= 0)
    {
        TArray<FString> Messages;
        Body.ParseIntoArray(Messages, TEXT("\n\n"), true);
        float Y = 215;
        for (const auto &Message : Messages)
        {
            const bool Sent = Message.StartsWith(TEXT("Me "));
            const float X = Sent ? 620 : 555;
            const FString Line = Message.Mid(Sent ? 2 : 4).TrimStart();
            const float Height = Line.Len() > 42 || Line.Contains(TEXT("\n")) ? 75 : 49;
            Rect(X, Y, 425, Height, Sent ? FLinearColor(.13f, .20f, .20f) : FLinearColor(.055f, .075f, .083f));
            Text(Line, X + 14, Y + 12, 19, Ink, 397);
            Y += Height + 9;
        }
    }
    if (View != ESAView::Messages || G->MessageIndex < 0)
        Text(Body, 557, 220, 20, Ink, 475);
    Rect(557, 750, 482, 1, Accent);
    Text(TEXT("Tab   Switch tabs      J / K   Messages"), 557, 768, 18, Muted);
    Text(TEXT("P / E / Esc   Close"), 557, 803, 18, Muted);
}

void ASAHUD::DrawDay(const ASAGameMode *G)
{
    const auto &Story = G->Story;
    const auto &Day = G->Today();
    const auto View = G->View;
    if (G->IsDoingTask())
    {
        Text(TEXT("Right-click    Stop task"), 93, 811, 18, Ink);
        return;
    }
    if (G->IsInspectingCloset())
    {
        const bool Room = View == ESAView::Room;
        const float Edge = Room ? 255 : 130;
        Rect(0, 0, Edge, 900, {.012f, .008f, .005f, .96f});
        Rect(1600 - Edge, 0, Edge, 900, {.012f, .008f, .005f, .96f});
        DrawCaption(Room ? TEXT("That's my bed. And my train.") : TEXT("The scratches are on the inside."), 23, 710);
        Rect(670, 801, 256, 47, {.02f, .025f, .025f, .8f});
        Text(TEXT("E / Click    Step back"), 693, 812, 20, Ink);
        return;
    }
    const FLinearColor Paper(.82f, .76f, .61f), Pen(.07f, .052f, .035f);
    if (View != ESAView::None)
        DrawRect({0, 0, 0, .81f}, 0, 0, Canvas->SizeX, Canvas->SizeY);
    if (View == ESAView::Photo)
    {
        DrawPhoto(G, 530, 60, 720);
        Text(TEXT("E / Click    Put down"), 708, 826, 20, Ink);
        return;
    }
    if (View == ESAView::Journal)
    {
        Rect(478, 110, 644, 680, Paper);
        Rect(509, 110, 2, 680, {.45f, .23f, .17f});
        if (G->JournalIndex >= 0)
        {
            Text(FString::Printf(TEXT("Day %d"), G->JournalIndex + 1), 555, 181, 36, Pen);
            Text(G->Content.Days[G->JournalIndex].Entry, 555, 280, 25, Pen, 490);
        }
        if (G->JournalIndex == -1)
            Text(TEXT("I haven't written anything yet."), 555, 280, 25, Pen, 490);
        Text(TEXT("J / K    Turn page       E / Esc    Close"), 555, 705, 20, Pen);
        return;
    }
    if (View == ESAView::List || View == ESAView::Copy)
    {
        const bool Copy = View == ESAView::Copy;
        constexpr float Left = 500;
        Rect(Left, 169, 600, 562, Paper);
        Text(TEXT("Today"), Left + 54, 221, 40, Pen);
        Rect(Left + 54, 292, 490, 2, Accent);
        if (Copy)
            Text(Day.Copy, Left + 54, 330, 26, Pen, 490);
        if (!Copy)
            for (int I = 0; I < Day.Tasks.Num(); ++I)
            {
                const FString Item = (Story.Done[I] ? TEXT("[x]   ") : TEXT("[ ]   ")) + G->GetTaskLabel(Day.Tasks[I]);
                Text(Item, Left + 54, 306 + 34 * I, 21, Pen, 505);
            }
        Text(TEXT("E / Click / Esc    Close"), Left + 54, 655, 19, Pen);
        return;
    }
    if (View != ESAView::None)
    {
        DrawPhone(G);
        return;
    }
    Rect(68, 52, 577, 95, {.017f, .025f, .025f, .82f});
    Text(FString::Printf(TEXT("Day %d     %02d:%02d       /       P   Phone"), Story.Day,
                        G->ClockMinutes / 60 % 24, G->ClockMinutes % 60), 91, 66, 18, Muted);
    Text(G->Guidance(), 91, 102, 21, Ink, 539);
    Rect(797, 447, 6, 6, Ink);
    if (G->TimeShade > 0)
        DrawRect({.007f, .008f, .011f, float(G->TimeShade)}, 0, 0, Canvas->SizeX, Canvas->SizeY);
    if (!G->TimeNote.IsEmpty())
        DrawCaption(G->TimeNote, 21, 744);
    if (!G->Prompt.IsEmpty())
    {
        Rect(480, 533, 640, 56, {.02f, .025f, .025f, .82f});
        Text(G->Prompt, 506, 549, 22, Ink, 590);
    }
    if (!G->Feedback.IsEmpty())
        DrawCaption(G->Feedback, 20 * G->Save->Settings.SubtitleScale, 686);
}
