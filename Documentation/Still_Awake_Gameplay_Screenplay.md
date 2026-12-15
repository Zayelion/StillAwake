# STILL AWAKE
## Gameplay Screenplay — Day / Night Implementation Blueprint

**Working draft:** 0.2  
**Purpose:** Translate the narrative into player-visible actions, camera direction, interactions, UI, scripted events, and progression requirements.  
**Presentation:** First-person or close player-controlled perspective. No voice acting required.

---

# How to read this document

This is a gameplay screenplay, not a conventional film script. It lists what the player does, what the game shows, what the protagonist communicates in text, and what must happen before progression continues.

## Notation

- **[SCENE]** — Opens a day, night, or scripted sequence.
- **[PLAYER CONTROL]** — The player can move and interact freely.
- **[OBJECTIVE]** — The current task displayed to the player.
- **[FORCED ATTENTION]** — The game briefly directs the player's view or movement toward a required story object.
- **[THOUGHT TEXT]** — Short text from the protagonist. No voice-over.
- **[INTERACT]** — An action the player must perform.
- **[PHONE]** — Phone UI, notification, or text conversation.
- **[JOURNAL]** — Journal UI or a written entry beside the bed.
- **[OPTIONAL]** — Discoverable content that is not required to progress.
- **[NIGHT GAMEPLAY]** — Sleep-management gameplay using the current light / closet / monster mechanics.
- **[FAIL POLICY]** — What happens if the player makes a mistake or loses a night.
- **[TRANSITION]** — Fade, time jump, or change between day and night.

**Control mapping:** Terms such as INTERACT, OPEN PHONE, USE LIGHT, and LOOK AT are action labels. Map them to the game's actual input bindings later. This document does not assume specific keys or buttons.

## Global implementation rules

1. The player must see every essential story beat even if they ignore optional objects.
2. Optional clues may deepen the story but must never be needed to understand the Guest, the duplicate room, or the ending.
3. Use forced attention sparingly. It is appropriate for the crooked picture tutorial, the altered family photograph, the closet evidence, and the duplicate-room reveal. Do not stop the player for every anomaly.
4. Some large environmental changes must not trigger dialogue, a marker, or an anomaly notification. The protagonist acts as if the changed environment is normal.
5. Daytime tasks are straightforward and establish a repeated routine. Nighttime systems add pressure to that routine.
6. The first night introduces the closet. A failed night restarts at bedtime with daytime work intact.
7. The Guest's physical existence is never objectively confirmed. Do not show an outside witness seeing it or provide an explanatory lore document.
8. The final replacement is fixed. It is not a fail state and cannot be prevented by perfect play.
9. Mara communicates by phone. No voice performance or fully animated supporting character is required.
10. The phone and journal should be reusable UI systems, not one-off screens for each scene.

---

# GLOBAL GAMEPLAY SYSTEMS

## Phone interface

**Open condition:** The player can open the phone during daytime free movement. At designated story moments, the game may show a notification indicator but should not automatically interrupt ordinary tasks unless the message is essential.

**Suggested tabs:**
- Messages
- Calendar / Reminders
- Email

**Required behavior:**
- Important conversations are authored and trigger at story beats.
- The player can reopen prior conversations.
- Optional messages and reminders provide character context but do not gate progression.
- The phone never diagnoses the protagonist or explains The Guest.

## Bedside journal

**Open condition:** Interact with the journal beside the bed during day or night preparation.

**Required behavior:**
- New entries are added at selected story beats.
- Entries are short and written in the protagonist's voice.
- Previous entries remain readable.
- Later handwriting or entries may become subtly questionable.

## Daily task system

Each day begins with a list. The player completes ordinary household actions to move between rooms and experience the environment.

### First-person checklist animations

Press E or left-click once on a task object. The player’s hands perform the action, then the list marks it complete. Movement, looking and other interactions resume when the hands lower. Escape pauses the action and resumes it from the same point. Chores already crossed off on Day 5 stay complete without playing an animation.

| Checklist item | Visible action |
| --- | --- |
| Make breakfast | Raise a plate, take a bite of toast and lower the plate. |
| Water the hall plant | Tilt the watering can, pour into the pot and lift the spout to stop the flow. |
| Bring in the mail | Lift the newspaper by its corners and tuck it under one arm. |
| Put away the dishes | Lift the dishes from the sink with both hands and move them aside. |
| Put away the laundry on the dresser | Gather the folded linens, smooth the top and put the stack away. |
| Put away the groceries | Open the refrigerator, put a carton of milk inside and close the door. |
| Tidy the bedroom dresser | Lift the top book and align it with the book underneath. |

### Rotating household chores

The lists in the scenes below describe the fixed story tasks. A new game adds a seeded rotation. Each of the 13 routine chores appears twice on Days 1–7, with a few days between visits. One deep clean joins that week’s list. Day 8 starts the next week with three routine chores and a different deep clean. Day 9 keeps its scripted ending. The player wakes up with the covers turned back on all nine mornings.

Aim at the named surface or the debris on the floor and press E or left-click. For jobs with several stops, the list shows completed steps and the prompt names the next stop. The final animation checks off the job. The player can walk and open doors while carrying a bag or bedding.

| Routine | Actions |
| --- | --- |
| Kitchen | Wash dishes under the tap before putting them away. Wipe the wall counter, island, breakfast table and dining table. Mix a salad for dinner. |
| Bedroom | Spread the covers, smooth them, tuck the left and right sides separately, then roll down the top. Washing the bedding falls on a different day. |
| Floors | Spot sweep and spot vacuum in changing locations. Sweep both entrances. Vacuum the hall runner and living room rug. |
| Bathroom | Wipe the mirror, vanity and toilet seat, then lift the lid and scrub inside the bowl. The tub has its own cleaning task. |
| Trash and dust | Carry the bag from beside the fridge to the rolling bin on the front porch. Dust a surface chosen for that day. |

The six deep cleans are hand vacuuming upholstery, dusting ceiling lights, cleaning the washer and dryer interiors, wiping baseboards, moving and vacuuming under downstairs furniture, and clearing and wiping the fridge. Furniture returns to its original position after cleaning.

#### Washing and replacing the bedding

Each of the 32 actions needs a fresh press of E or a left-click. Left and right are measured from the foot of the bed facing the headboard.

1. Set the four pillows and cushions aside one at a time. Gather the covers into a bundle at the foot of the bed.
2. Carry the bundle to the laundry room beside the garage. Use the washer, then the dryer. The dryer jumbles the sheet, quilt and throw according to the run seed. The cloth keeps its mass as it folds and moves.
3. Put the load in the basket on the washer. Lift the basket, walk upstairs and set it down at the foot of the bed.
4. Take the sheet from the basket. Spread it on the bed, smooth it flat, tuck the left side, tuck the right side and roll down the top. Repeat those six actions for the quilt and then the throw.
5. Return each pillow and cushion to the head of the bed. The last placement checks off the chore.

**Important contrast:** If the kitchen changes completely on Day 3, the task remains “Make breakfast.” The game does not point out the changed kitchen. Do not add an anomaly marker simply because the art has changed.

## Mandatory and optional content

Every day/night sequence below separates:
- **Mandatory path:** Required actions and story information.
- **Optional discoveries:** Additional content for observant players.

The mandatory path should always be sufficient to understand the full story.

---

# ACT I — THE ORDINARY ROUTINE

# DAY 1 — THE ROUTINE

## Scene 1.1 — Wake up

**[SCENE: BEDROOM — MORNING]**

1. Fade in from black to the protagonist's bedroom.
2. Show an ordinary, lived-in bedroom. No visible anomalies.
3. Allow a brief view of the room before control is given.
4. **[PLAYER CONTROL]** Enable movement and basic look controls.
5. Place the daily task list somewhere obvious, such as on the bedside table or bedroom door.
6. **[OBJECTIVE]** `Check today's tasks.`
7. **[INTERACT]** Player picks up or reads the task list.

**Task list — Day 1:**
- Make breakfast.
- Water the plant.
- Bring in the mail.
- Wash / put away the dishes.

## Scene 1.2 — Teach the house routine

**[PLAYER CONTROL]** Player completes the tasks in any supported order.

Suggested sequence:

1. Leave bedroom and enter kitchen.
2. **[OBJECTIVE]** `Make breakfast.`
3. **[INTERACT]** Complete the existing breakfast interaction.
4. Eat or finish the interaction; do not require a complex cooking system unless already present.
5. **[OBJECTIVE]** `Water the plant.`
6. **[INTERACT]** Pick up watering item and water the plant.
7. **[OBJECTIVE]** `Bring in the mail.`
8. **[INTERACT]** Retrieve mail from the designated location.
9. **[OBJECTIVE]** `Wash / put away the dishes.`
10. **[INTERACT]** Complete the dish interaction.

Keep the environment consistent. The purpose is to teach movement, interaction, and the layout of the home.

## Scene 1.3 — Crooked picture tutorial

**Trigger:** Player passes within the designated trigger area in front of the crooked picture.

1. **[FORCED ATTENTION]** Briefly slow or pause movement.
2. Rotate the camera toward the picture. Do not use a jumpscare or dramatic sound.
3. **[THOUGHT TEXT]**

   > The picture is crooked. I should fix that.

4. **[OBJECTIVE]** `Straighten the picture.`
5. Show a simple interaction hint for the picture.
6. **[INTERACT]** Player adjusts / rotates the frame until it is straight.
7. Play a subtle confirmation sound.
8. Return full movement control.

**Implementation note:** This teaches a specific narrative pattern: the protagonist notices a small issue, the game calls attention to it, and the player corrects it. Reuse this pattern only for selected story-critical anomalies.

## Scene 1.4 — Phone / Mara introduction

1. Display a phone notification near the end of the afternoon.
2. **[PHONE]** Player opens the phone.
3. Open the Messages tab and show a short conversation.

**Mara:** “Hey! Still good for Sunday? I'll bring something to eat.”  
**Protagonist:** “Yeah, that'd be nice.”  
**Mara:** “Good. It's been a while. Get some rest before then.”

4. Player closes phone.
5. No additional plot explanation.

## Scene 1.5 — Journal introduction

1. Player returns to bedroom.
2. **[OBJECTIVE]** `Get ready for bed.`
3. **[INTERACT]** Player examines the journal beside the bed.
4. **[JOURNAL — ENTRY 1]**

   > I need to get back on top of things. The house isn't going to clean itself. I should try to get some proper sleep tonight.

5. Player closes journal.
6. **[OBJECTIVE]** `Begin bedtime routine.`
7. Transition to Night 1 when the player completes the required preparation.

---

# NIGHT 1 — TUTORIAL: LEARNING TO SLEEP

## Scene 1.6 — Establish the bedtime routine

**[SCENE: BEDROOM — NIGHT]**

**[FAIL POLICY]** Retry at lights-on if the Guest attacks or the Sanity meter fills.

1. Show the bedroom at night. The closet door is closed.
2. **[OBJECTIVE]** `Complete your bedtime routine.`
3. Player performs the currently designed preparation interactions. Keep this short and clear.
4. Introduce the room's light controls one at a time.
5. **[OBJECTIVE]** `Turn off the light when you're ready.`
6. **[INTERACT]** Player turns off the light.
7. Allow a short quiet pause.

## Scene 1.7 — First appearance

1. Play a very subtle sound from the closet.
2. Do not immediately show the creature.
3. Allow the player to look toward the closet.
4. A slight movement or partial silhouette appears in the closet opening.
5. **[THOUGHT TEXT]**

   > What was that?

6. **[OBJECTIVE]** `Use the light.`
7. **[INTERACT]** Player activates the basic light response.
8. The silhouette withdraws or becomes indistinct.
9. Explain the basic relationship between light and the threat using a short UI hint—not dialogue.
10. Give the player another opportunity to repeat the action.

## Scene 1.8 — Finish tutorial

1. Watch for another movement at the closet.
2. Let the player remain in the room for a short, controlled period.
3. The game confirms the basic night loop: observe the room, manage light, watch the closet, and complete the attempt to sleep.
4. Fade to black.
5. **[TRANSITION]** Morning.

## Scene 1.9 — Morning after Night 1

1. Fade in to the daytime bedroom / hall.
2. Show the picture frame the player straightened on Day 1.
3. It is crooked again, but now angled in the opposite direction.
4. Do not force the camera to it. Let observant players spot the change.
5. Begin Day 2.

---

# DAY 2 — SMALL INCONSISTENCIES

## Scene 2.1 — Daily tasks

1. Player wakes in the bedroom.
2. **[OBJECTIVE]** `Check today's tasks.`
3. Player reads the list.

**Task list — Day 2:**
- Make breakfast.
- Water the plant.
- Put away the laundry.
- Check the mail.

4. Player completes the daily tasks using the same basic interactions learned on Day 1.
5. Keep the house mostly consistent.

## Scene 2.2 — Minor anomalies

**[MANDATORY]** During ordinary movement, place a few small discrepancies:
- A mug is not in its usual place.
- A cabinet door is open.
- A small object has shifted.

Do not stop the player for all of them. At most one may receive a subtle protagonist reaction, and even that reaction should be understated.

**[OPTIONAL]** A player who checks the mug's usual location may find a faint ring or mark suggesting it was moved.

## Scene 2.3 — Mara checks in

1. Deliver a phone notification after the player completes a portion of the chores.
2. **[PHONE]** Player opens Messages.

**Mara:** “You sounded pretty tired yesterday. Everything okay?”  
**Protagonist:** “Just didn't sleep much.”  
**Mara:** “Again? I'm sorry. Try to take it easy today. I'm around if you need me.”

3. Player closes phone.

## Scene 2.4 — Journal

**[JOURNAL — ENTRY 2]**

> Barely slept. I keep thinking I left things in one place and finding them somewhere else. Maybe I'm just tired.

4. Player can close journal and continue.
5. Once daily tasks are complete, progress to Night 2.

---

# NIGHT 2 — SOMETHING MOVES

## Scene 2.5 — Begin night

1. Transition to bedroom at night.
2. Player performs the established bedtime routine.
3. The closet is closed at first.
4. Start the night gameplay using the basic light / closet rules.

## Scene 2.6 — Movement in the dark

1. At a scripted point, the player looks away from the closet or lets the room become dark.
2. The Guest's silhouette changes position.
3. If the player looks back, it is slightly closer or more visible.
4. Provide a readable cue before any pressure action.
5. Player uses the light response to make the shape withdraw.
6. Repeat with a slightly shorter safe window than Night 1, but do not make the mechanic unfair.

**[FAIL POLICY]** If the player makes a mistake, use the night failure behavior established by the current game design. Do not reveal new lore through a death screen. Make it clear what cue they missed and allow a retry.

## Scene 2.7 — Night ends

1. After the player completes the night requirements, fade to morning.
2. No definitive evidence of the creature remains in the room.
3. Begin Day 3.

---

# ACT II — THE HOUSE STOPS AGREEING

# DAY 3 — THE WORLD CHANGES WITHOUT ASKING

## Scene 3.1 — The changed kitchen

**[SCENE: KITCHEN — MORNING]**

1. Fade in to the kitchen.
2. The kitchen is now substantially different from Days 1–2. Change several large visual elements: cabinetry, surfaces, decoration, arrangement, wall details, or furniture.
3. Do not show a transition or animation that explains the change.
4. Do not play an anomaly sound.
5. Do not add a special objective or thought text.
6. The normal task list appears.

**Task list — Day 3:**
- Make breakfast.
- Water the plant.
- Put away groceries.
- Tidy the bedroom.

7. **[PLAYER CONTROL]** Player completes breakfast in the altered kitchen as if the room were normal.
8. Ensure all required task interactions remain readable and usable despite the visual changes.

**Critical direction:** The game must not acknowledge that the kitchen is different. This is the first large “normalized” change. The player should feel that the game itself is pretending nothing happened.

## Scene 3.2 — The family photograph

**Trigger:** Player enters the bedroom after completing or approaching the day's basic tasks.

1. **[FORCED ATTENTION]** Stop or slow the player and turn the camera toward the photograph beside the bed.
2. **[THOUGHT TEXT]**

   > That's the picture of me and my parents. Something's wrong with it.

3. **[OBJECTIVE]** `Look closer at the photograph.`
4. **[INTERACT]** Player examines the photograph.
5. Move to a closer inspection view.
6. Show a strange, monster-like shape standing behind the family. Keep it partially obscured and not clearly identifiable.
7. Let the player rotate or inspect the photo if that interaction is supported.
8. Return to normal view.

**Optional detail:** A small visual detail in the background of the photograph may match a shape later seen in a reflection.

## Scene 3.3 — Message Mara

1. Display a phone notification after the photograph inspection.
2. **[PHONE]** Player opens Messages.
3. Present the following conversation, either as automatically received messages or as a simple authored exchange:

**Protagonist:** “Hey, you know that photo of me and my parents?”  
**Mara:** “The one next to your bed?”  
**Protagonist:** “Yeah. Did you ever notice anything weird about it?”  
**Mara:** “Not that I remember. Why?”  
**Protagonist:** “There's someone behind us. I don't think they were there before.”  
**Mara:** “Maybe you're exhausted, but that's still unsettling. Are you okay?”  
**Protagonist:** “I don't know. I think I'm losing my shit, or I need more sleep.”  
**Mara:** “Could be the lack of sleep making everything harder. I believe you that it scared you, though. I'm here.”

4. Player closes phone.
5. Mara never says that she sees the figure. Do not include a photograph attachment that proves or disproves it.

## Scene 3.4 — Journal

**[JOURNAL — ENTRY 3]**

> The kitchen looked different this morning. I don't know how to explain it. I made breakfast anyway. The picture by my bed is worse. There is someone standing behind us.

4. Player can revisit prior entries.
5. Progress to Night 3 after required day tasks are complete.

---

# NIGHT 3 — IT APPEARS IN REFLECTIONS

## Scene 3.5 — Begin night

1. Player performs the established bedtime routine.
2. Begin normal light / closet gameplay.
3. At first, the closet appears empty or the Guest is difficult to see.

## Scene 3.6 — Reflection event

1. At a selected moment, the player sees the bedroom or room beyond it reflected in a dark surface (mirror, television, dark window, or other existing prop).
2. The Guest is visible in the reflection, even though it is not directly visible when the player turns to face the closet.
3. Do not freeze the game for a long cinematic. Let the player discover the image while managing the room.
4. If the player turns back toward the reflective surface, the figure may disappear or be less clear.
5. The player continues using established light mechanics.

**Optional detail:** A brief shape in the reflection resembles the shape in the family photograph.

## Scene 3.7 — End night

1. After required survival conditions are met, transition to morning.
2. The reflection is normal in daylight.
3. Begin Day 4.

---

# DAY 4 — EVIDENCE FROM THE INSIDE

## Scene 4.1 — Tasks and guided closet objective

1. Player wakes and reads the task list.

**Task list — Day 4:**
- Make breakfast.
- Put away the laundry.
- Check the bedroom.
- Tidy the hallway.

2. Player completes routine tasks.
3. When they approach the bedroom or the relevant storage area, trigger a guided thought.

**[THOUGHT TEXT]**

> I should check the closet. I don't remember leaving it like that.

4. **[OBJECTIVE]** `Check the closet.`
5. Player approaches and opens the closet.

## Scene 4.2 — Marks inside the closet

1. Show scratches, pressure marks, disturbed dust, or damage on the inner face of the closet door or wall.
2. **[FORCED ATTENTION]** Briefly highlight the marks through camera framing, not a glowing objective marker.
3. **[THOUGHT TEXT]**

   > Those weren't there yesterday.

4. **[OBJECTIVE]** `Look closer.`
5. **[INTERACT]** Player inspects the damage.
6. Show the marks from close range. The direction of the damage should suggest pressure from the inside, but must not prove it.
7. Return player control.

## Scene 4.3 — Journal / optional phone context

**[JOURNAL — ENTRY 4]**

> I checked the door before bed. I know I did. These marks weren't here yesterday.

**[OPTIONAL PHONE CONTENT]** If the player opens Calendar / Reminders, show one subdued reminder such as:

> Appointment — Today, 10:30 AM  
> Missed appointment. Contact the office to reschedule.

Do not identify this missed appointment as the cause of the house events. It is simply evidence that the protagonist has ongoing responsibilities and attempts to manage their life.

**[OPTIONAL ENVIRONMENTAL CLUES]**
- Dust dragged from beneath a piece of furniture.
- A chair facing a wall.
- A mark or scuff leading toward the bedroom.

The player does not need to find any of these to progress.

## Scene 4.4 — Progress to Night 4

1. Player finishes remaining chores.
2. Return to bedroom and begin the bedtime routine.
3. Transition to Night 4.

---

# NIGHT 4 — THE CLOSET OPENS

## Scene 4.5 — Night begins

1. Show the bedroom at night. The closet door is closed, but not quite aligned with its frame.
2. Player performs the established sleep preparation.
3. Start the normal light / closet gameplay.

## Scene 4.6 — Active pressure from the closet

1. Play a sound from inside the closet.
2. The closet door moves slightly.
3. The player receives a readable cue and a response window.
4. The door moves farther when the player fails to maintain the required light / attention response.
5. A hand, limb, or partial shape appears around the door edge.
6. If the player responds correctly, the shape withdraws but does not vanish for the rest of the night.
7. Repeat the event with a different timing or position so the player cannot simply wait for one scripted cue.
8. Keep the monster partially obscured. Do not reveal a full face.

**[NIGHT GAMEPLAY]** This is the first genuinely frightening challenge. Use the established light mechanics in a more demanding configuration. Any new mechanic must be introduced with a safe cue before it can cause a failure.

**[FAIL POLICY]** Failures must be readable. Do not use unavoidable surprise attacks. A retry should preserve the player's understanding of what action was needed.

## Scene 4.7 — End night

1. Once the player survives the required duration / sequence, the closet slowly closes or becomes still.
2. Cut to morning.
3. Do not show proof that the creature was physically there.
4. Begin Day 5.

---

# DAY 5 — THE ROUTINE IS COPIED

## Scene 5.1 — Chores already completed

1. Player wakes and reads the daily list.

**Task list — Day 5:**
- Make breakfast.
- Water the plant.
- Put away the dishes.
- Bring in the mail.

2. Player enters the kitchen.
3. One or more chores appear to have been completed already. For example:
   - Dishes are clean and put away.
   - The plant is already watered.
   - Mail has been placed in its usual location.
4. Do not show a character performing these actions.
5. Do not explain the completed chores.
6. The task list may mark one or more tasks complete without player input, or leave them active but allow the player to verify the result.

## Scene 5.2 — The second task list

1. Place a second list in an ordinary location, such as on the counter beside the original list.
2. **[FORCED ATTENTION]** Direct the camera toward it only after the player has had a chance to notice the completed chores.
3. **[THOUGHT TEXT]**

   > I didn't write this. Did I?

4. **[OBJECTIVE]** `Read the second list.`
5. **[INTERACT]** Player examines it.

**Second list text:**
- Make breakfast.
- Water the plant.
- Put away the dishes.
- Bring in the mail.
- Go to sleep.

6. The handwriting should resemble the protagonist's but can have one small inconsistency.
7. The final item is the only new instruction.
8. Let the player compare it with their original list if possible.

## Scene 5.3 — Message Mara

1. Deliver a message from Mara.
2. **[PHONE]** Player opens Messages.

**Mara:** “Are you still coming by this weekend?”  
**Protagonist:** “I don't know. I don't really feel like myself right now.”  
**Mara:** “You don't have to decide today. I just want to see you.”  
**Protagonist:** “I know. Sorry.”  
**Mara:** “You don't need to apologize to me.”

3. Player closes phone.
4. After closing the phone, show the protagonist's repeated checking behavior through a small, non-intrusive interaction: the phone screen briefly wakes with no new message, or the player may reopen it and see no change. Do not imply Mara has done anything wrong. The protagonist understands that Mara is being kind, but the feeling of being a burden remains.

## Scene 5.4 — Optional lost opportunity

**[OPTIONAL]** Player opens Email and finds an old message that shows they were capable of meaningful work or had received a promising opportunity. Example:

> Thanks for sending your portfolio. We were impressed with the work and would like to arrange a follow-up conversation. Let us know what times work for you.

A saved draft or unanswered follow-up remains. Do not explain why it was never sent. Let the player infer that the protagonist has struggled to maintain opportunities despite talent.

## Scene 5.5 — Journal

**[JOURNAL — ENTRY 5]**

> Some of the things on my list were already done. I don't remember doing them. There was another list in the kitchen. It looked like mine. I don't know what to think.
>
> Mara wasn't even upset with me. I know that. I still felt like I was being a burden. I hate that knowing something doesn't make the feeling go away.

6. Player closes journal and completes any remaining chores.
7. Transition to Night 5.

---

# NIGHT 5 — IT KNOWS THE ROUTINE

## Scene 5.6 — Begin night

1. Start the same familiar bedtime routine.
2. The closet is closed, but the player sees a slight movement earlier than on previous nights.
3. Start the existing light / monster gameplay.

## Scene 5.7 — The Guest anticipates the player

1. The Guest begins moving when the player's attention is directed elsewhere.
2. It appears to react to the player's repeated behaviors: when the player uses a light, checks the closet, or turns away.
3. The threat should feel as though it has learned the routine.
4. Introduce one additional manageable responsibility if the current game mechanics support it. Candidate: the player must monitor two existing light sources or respond to a secondary room cue.
5. Teach the new responsibility with a safe cue before it becomes part of the pressure loop.
6. Continue the night with a more layered challenge than Night 4.

**Production note:** Do not add a complicated new system just to make Night 5 harder. More deliberate timing, more varied cues, and a more active monster can create escalation using existing mechanics.

## Scene 5.8 — End night

1. Player completes the survival sequence.
2. The Guest is closer to the bedroom than it has been before.
3. Transition to Day 6.

---

# DAY 6 — THE ROOM BEHIND THE CLOSET

## Scene 6.1 — Morning and task list

1. Player wakes.
2. **[OBJECTIVE]** `Check today's tasks.`
3. Player reads the list.

**Task list — Day 6:**
- Make breakfast.
- Retrieve the missing personal item.
- Check the bedroom.
- Finish the remaining chores.

4. Player completes the ordinary tasks.
5. The missing personal item is not in its normal location.

## Scene 6.2 — Guided investigation

1. **[THOUGHT TEXT]**

   > Where did I put it? I had it yesterday.

2. **[OBJECTIVE]** `Look in the closet.`
3. Player enters the bedroom and approaches the closet.
4. The closet looks deeper than it should. The clothes and items at the front partially obscure a dark opening behind them.
5. **[FORCED ATTENTION]** Frame the opening.
6. **[THOUGHT TEXT]**

   > That's not possible.

7. **[OBJECTIVE]** `Move the clothes and look inside.`
8. **[INTERACT]** Player shifts the clothes or opens the hidden view.

## Scene 6.3 — The duplicate room

1. Reveal a room behind the closet. It resembles the protagonist's bedroom.
2. The player can look into it. Depending on production scope, allow a few steps inside or keep the player at the threshold.
3. Show familiar objects that went missing from the house:
   - The missing personal item.
   - A duplicate of the family photograph.
   - One or two recognizable bedroom objects.
4. Show that the room is similar but wrong: proportions, object placement, wall details, or lighting do not match the real bedroom.
5. Do not show The Guest standing in the room.
6. Allow the player to inspect at least two objects, but only one interaction needs to be mandatory.
7. The mandatory inspection should establish that the missing item is here and that the room is a copy of the protagonist's space.
8. Return the player to the actual bedroom.

## Scene 6.4 — Journal revelation

**[JOURNAL — ENTRY 6]**

> There is another room behind my closet. Who made it? The walls are the same. The bed is mine. Some of my things are here. What the fuck is going on? I must find out.
>
> *What can I trust?*  
> *(scribbled underneath)*

9. Player closes journal.
10. The main story revelation is now delivered: the thing in the closet and the changes in the home appear to be part of the same process. Something is rebuilding the protagonist's world using pieces of their life.
11. Do not explicitly explain whether The Guest is a real creature, the protagonist's unremembered actions, or something else.
12. Transition to Night 6.

## Scene 6.5 — Optional duplicate-room clues

**[OPTIONAL]**
- A second list written in the protagonist's handwriting.
- An object from an earlier day placed in the wrong room.
- A photograph where the unfamiliar figure is closer to the camera.
- A journal page that looks like the protagonist started writing but stopped.

These clues must not add a new required plot explanation.

---

# NIGHT 6 — THE BEDROOM CHANGES

## Scene 6.6 — Start night

1. Begin in the familiar bedroom.
2. Player completes the established bedtime routine.
3. Start the existing night mechanics.

## Scene 6.7 — Environment replacement during play

1. At selected moments, subtly replace or reposition familiar room assets.
2. Do not change everything at once. The player should catch differences at the edge of their attention.
3. A familiar object may appear with the duplicate room's version of its texture or placement.
4. The closet appears deeper or more open than before.
5. The Guest becomes visible in the bedroom threshold or just outside direct view.
6. The player uses the established light and survival actions.
7. Give clear warning cues before every dangerous action.
8. Increase pressure compared with Night 5, but preserve readable counterplay.

## Scene 6.8 — End night

1. Player survives.
2. Cut to morning.
3. The house appears to have returned to normal or nearly normal.
4. Begin Day 7.

---

# ACT III — THE LAST NIGHT THAT FEELS LIKE A VICTORY

# DAY 7 — A QUIET HOUSE

## Scene 7.1 — Normal morning

1. Fade in to the protagonist's bedroom.
2. The closet is closed.
3. Restore familiar room dressing.
4. The kitchen appears in its original layout.
5. The main photographs and familiar objects appear to be back in place.
6. Do not play anomaly cues or force attention to objects.

**Task list — Day 7:**
- Make breakfast.
- Water the plant.
- Put away the dishes.
- Tidy the bedroom.

7. Player completes the tasks. These can echo Day 1's actions so the player feels the game returning to its beginning.

## Scene 7.2 — Journal and Mara

**[JOURNAL — ENTRY 7]**

> Nothing happened this morning. I should be relieved. I don't know why that makes me more nervous.

**[PHONE — MESSAGE FROM MARA]**

**Mara:** “How's today going?”  
**Protagonist:** “Quiet. I think I'm okay.”  
**Mara:** “I'm glad. You don't have to figure everything out today.”

The exchange is ordinary and caring. Mara does not solve the problem or promise that it is over.

8. Player closes phone and completes the day's remaining tasks.
9. Transition to Night 7.

---

# NIGHT 7 — THE LONG NIGHT

## Scene 7.3 — Begin final night

1. Start in the bedroom at night.
2. The closet is already slightly open or visibly disturbed.
3. Player completes the established bedtime routine.
4. Begin the most difficult version of the light / closet gameplay.

## Scene 7.4 — Full escalation

1. The Guest is visible more often than on previous nights, but its identity remains obscured.
2. It advances farther from the closet than it has before.
3. The room's visual details become less reliable. Use subtle changes from the duplicate room.
4. Layer the previously taught mechanics into a sustained challenge.
5. The player must monitor the room, use light, and respond to the Guest's movement.
6. Keep cues readable and response windows fair. Do not introduce a completely new mechanic without teaching it.
7. Avoid a conventional combat sequence. The player is trying to get through the night, not defeat the creature with a weapon.
8. Continue until the final survival sequence is complete.

## Scene 7.5 — Apparent survival

1. The Guest stops moving.
2. The closet slowly closes or becomes still.
3. The lights stabilize.
4. The room becomes quiet.
5. Do not show a corpse, defeat animation, or clear proof that the creature has been destroyed.
6. Hold the quiet for several seconds.
7. Fade to morning.

**Important:** The player has survived the seventh night. Let this feel like a victory. Do not telegraph that the replacement is already complete.

---

# EPILOGUE — THE EASY NIGHT

# DAY 8 — BACK TO NORMAL

## Scene 8.1 — Morning after the final night

1. Fade in to the familiar bedroom.
2. The environment is normal and stable.
3. The closet is closed.
4. The original kitchen layout is present.
5. The family photograph looks normal.
6. Do not place obvious anomaly clues.

**Task list — Day 8:**
- Make breakfast.
- Water the plant.
- Bring in the mail.
- Wash / put away the dishes.

7. Player completes the chores. Use the same interactions and locations from Day 1 wherever possible.
8. The day should feel calm and familiar. No major scripted scares.

## Scene 8.2 — Mara check-in

1. Phone notification appears.
2. **[PHONE]** Player opens Messages.

**Mara:** “How are you feeling today?”  
**Protagonist:** “Better. I actually got some rest.”  
**Mara:** “Good. You really needed that.”

3. Player closes phone.
4. Do not add an ominous reply or mysterious notification.

## Scene 8.3 — Journal

**[JOURNAL — ENTRY 8]**

> I slept. I actually slept. I don't know when I last woke up feeling rested. I hope tonight is the same.

5. Player closes journal.
6. Finish any remaining ordinary chores.
7. Progress to Night 8.

---

# NIGHT 8 — THE LAST NIGHT

## Scene 8.4 — Familiar bedtime routine

1. Start with the lamp on. The bedroom, closet and TV are familiar.
2. Turn off the light to sleep. Exposed pressure peaks tonight.
3. Watch for the Guest and for hands at the edge of the mattress. Use the light and shoo the cat if it appears.
4. Balance time under the covers with attention to the TV. The figure keeps moving while hidden from view.
5. Finish the Sleep meter and fade into the final morning. A failed attempt returns to bedtime.

---

# DAY 9 — THE REPLACEMENT

## Scene 9.1 — Wake up

1. Fade in to the bedroom.
2. The player wakes after an apparently good night's sleep.
3. Do not show the original bedroom.
4. The bedroom is now the completed version of the duplicate room from Day 6.
5. The furniture, wall details, photographs, and personal objects have all been replaced.
6. The closet is ordinary and closed. There is no visible monster.
7. Do not play a scare sting. The horror comes from recognition.

## Scene 9.2 — The player explores the new normal

1. **[PLAYER CONTROL]** Give the player movement.
2. Do not display an anomaly objective.
3. The player may inspect the bedroom and exit into the hallway.
4. The rest of the house has also been replaced. The kitchen is now the altered version seen earlier, but it is presented as the normal house.
5. The task list is present in its usual location.

**Final task list:**
- Make breakfast.
- Water the plant.
- Put away the dishes.
- Get ready for the day.

6. The list looks ordinary. Its handwriting may resemble the protagonist's.
7. The game does not tell the player that anything is wrong.

## Scene 9.3 — The photograph

1. The player moves through the bedroom or hallway and sees the family photograph.
2. The photograph is now the same basic composition as the original picture, but the protagonist's place in it is occupied by the unfamiliar person who appeared in earlier changes.
3. The photograph is straight and properly positioned.
4. Do not use [FORCED ATTENTION].
5. Do not show a thought prompt such as “Something's wrong.”
6. The protagonist does not react.
7. Hold the image long enough for the player to recognize the replacement.

## Scene 9.4 — Final phone clue

**Option A — Include in the main ending:**

1. A phone notification appears naturally while the player is exploring.
2. **[PHONE]** Player opens Messages.
3. The player sees a message sent to Mara at a time when the protagonist was asleep.

**Outgoing message, timestamp 2:17 AM:**

> I feel like myself again. Thanks for checking in.

4. The writing style should feel slightly unlike the protagonist's previous messages, but not so different that it confirms another person wrote it.
5. Mara's latest reply can be ordinary and supportive. It must not confirm a supernatural event.

**Option B — Optional clue:**

The phone notification is not forced. Players who open the phone find the outgoing message. This preserves a quieter ending and rewards observant players.

## Scene 9.5 — Final journal and ending image

1. The journal is open or positioned where the player can see it.
2. **[JOURNAL — FINAL ENTRY]**

   > I slept well. I feel like myself again.

3. The handwriting looks familiar but has a subtle inconsistency. Do not explain it.
4. The player has no monster to fight and no task that can restore the original home.
5. Return the camera to the replaced family photograph.
6. Hold the image.
7. Cut to black.
8. Display the title:

   **STILL AWAKE**

9. End.

---

# NIGHT GAMEPLAY ESCALATION SUMMARY

This table describes the intended experience. The exact balancing, timing, and mechanics should be mapped to the systems already implemented in the game.

| Night | Story function | Required gameplay experience | Difficulty intent |
|---|---|---|---|
| Night 1 | Learn the switch | Lamp starts on, closet moves in darkness | 13 seconds of sleep |
| Night 2 | Read the closet | Start in darkness | 14 seconds |
| Night 3 | Check the sides of the bed | Hands can leave a sleeping cat | 18 seconds |
| Night 4 | Learn covered recovery | Pressure builds faster in the open | 21 seconds |
| Night 5 | Check the TV | The figure advances when unwatched | 24 seconds |
| Night 6 | Divide attention | Alternate watching the TV and recovering | 28 seconds |
| Night 7 | Sustain the routine | More frequent movement opportunities | 36 seconds |
| Night 8 | Survive the final night | All threats and peak exposure pressure | 40 seconds |

## Daytime changes in the playable house

- Once the list is open, approaching the kitchen mug can trigger a pickup. The character sets it down on a different counter. Right-click ends the habit early.
- A checklist action can be stopped with right-click. The same interaction resumes it. The checklist stays open to unfinished work. A rag follows the hand and clears the dirt it touches. Interrupted wipes leave the remaining spots in place.
- The clock can jump after breakfast, a stretch of focused work or a memory gap. Drowsiness and memory gaps briefly darken the view. During a memory gap, the mug can move.
- A cat can spill a drink, tear the living room curtain or break the hall vase. The cat avoids the player. Check the list for the repair after breakfast. Mara visits through the front door and moves the book on the hall table.
- The sunlight and distant woods turn a quarter turn each morning. Beginning on day three, the study and dining room exchange places on alternating mornings. Their furniture and chore targets move together. In shadow, watch for eyes beyond 3.4 metres.

## General night rules

- Never introduce a lethal mechanic before the player has seen its cue and learned its response.
- Escalate by layering known actions, increasing pressure, varying timing, and changing the environment—not by making the monster randomly unavoidable.
- Keep the Guest partially obscured. The player should recognize its presence without learning a complete creature design or backstory.
- The night gameplay should feel like work. The player is not simply waiting for scares; they are actively managing conditions to attempt sleep.
- Each fixed 1/60-second tick checks for a movement opportunity (MO). The run seed determines the rolls. Higher difficulty increases the rate. A quiet limit keeps the closet from staying dormant for a whole night.
- Darkness fills Sleep. Sanity shows accumulated distress. At 100% the attempt fails. While exposed, darkness has a lower cost than light. Late-night pressure can outweigh its recovery. Under the covers distress falls quickly with either lamp setting. The threats continue to move.
- E or left click turns the light on to repel the Guest and clear the hands. If a cat appears, lower the covers and use the same input to shoo it before switching off.
- Right-click raises and lowers the covers. Watch the TV to reverse the figure's progress. Once it has fully escaped, the next glance at the screen or lowering of the covers triggers the attack.
- The ending after Night 8 does not depend on the player's performance on Night 7.

# REQUIRED ASSET / UI / CONTENT CHECKLIST

## Reusable interfaces

- [ ] Daily task list
- [ ] Phone frame and notification indicator
- [ ] Messages screen
- [ ] Calendar / reminders screen
- [ ] Email screen
- [ ] Bedside journal screen
- [ ] Journal entry history
- [ ] Short protagonist thought-text display
- [ ] Interaction prompt for inspect / correct / use

## Core environment assets

- [ ] Baseline bedroom
- [ ] Baseline kitchen
- [ ] Hallway / picture location
- [ ] Family photograph — original version
- [ ] Family photograph — early altered version with distant shape
- [ ] Family photograph — final replacement version
- [ ] Closet — normal version
- [ ] Closet — scratched interior version
- [ ] Closet — deep / impossible version
- [ ] Duplicate bedroom dressing
- [ ] Day 3 altered kitchen dressing
- [ ] Day 9 completed replacement-house dressing
- [ ] A small set of recurring personal possessions

## Story-critical scripted events

- [ ] Day 1 forced crooked-picture tutorial
- [ ] Night 1 lamp and first silhouette
- [ ] Morning-after-Night-1 picture crooked in the opposite direction
- [ ] Day 3 normalized kitchen transformation
- [ ] Day 3 forced family-photo inspection
- [ ] Day 3 Mara conversation
- [ ] Night 3 reflection appearance
- [ ] Day 4 forced closet inspection and internal marks
- [ ] Night 4 active closet opening
- [ ] Day 5 chores apparently completed without player input
- [ ] Day 5 second task list
- [ ] Night 5 Guest anticipates player behavior
- [ ] Day 6 mandatory duplicate-room reveal
- [ ] Night 6 bedroom replacement details
- [ ] Day 7 apparent return to normal
- [ ] Night 7 final survival sequence
- [ ] Day 8 normal chores and positive Mara exchange
- [ ] Night 8 full bedside challenge
- [ ] Day 9 completed replacement of house and photograph
- [ ] Final journal entry
- [ ] Title / ending transition

## Optional content

- [ ] Missed appointment / rescheduling reminder
- [ ] Positive work feedback and unanswered follow-up
- [ ] Extra moved objects and dust trails
- [ ] Early duplicate-room clues
- [ ] Additional journal handwriting inconsistencies
- [ ] Unremembered outgoing phone message (if not included in mandatory ending)

---

# IMPLEMENTATION NOTES / QUESTIONS TO RESOLVE

These are deliberately left open until the existing mechanics and production scope are reviewed.

1. **Exact bedtime routine:** Which physical actions does the player currently perform before attempting sleep? Insert those actions into every night rather than inventing a separate routine for each one.
2. **Light mechanics:** Confirm which lights are player-controlled, whether they can fail, and what visual cue tells the player that a light is protecting them.
3. **Closet mechanics:** Confirm whether the player must watch the closet continuously, respond to door movement, or use another existing interaction.
4. **Night failure behavior:** Decide whether later-night failure restarts the night, rolls back to a checkpoint, or uses another design. Keep the reason for failure readable.
5. **Phone interaction depth:** Decide whether the player selects simple replies or reads fully authored conversations. Fully authored exchanges are sufficient and cheaper.
6. **Duplicate-room access:** Decide whether the player physically enters a compact duplicate room or only sees it through the closet. A short, controlled space is enough.
7. **Day 9 exploration length:** The final reveal may be a short walk through the bedroom and kitchen. It does not need a full playable day.
8. **Final message:** Decide whether the unremembered 2:17 AM outgoing text is mandatory or optional. The changed photograph and final journal entry are sufficient to carry the ending without it.
