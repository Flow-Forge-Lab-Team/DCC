#pragma once

struct CastLine
{
    const char* Clip;
    const char* Words;
    const char* Role;
};

// A spoken line and its subtitle always travel together.
namespace NightCast
{
    inline constexpr CastLine Gifts{"VCGifts","Here. Take my sword. Anything else you find down there, you keep.","Keeper"};
    inline constexpr CastLine Bailiff{"VCBailiff","Unauthorized repairs detected. The Custodian will now remove the obstruction.","Service"};
    inline constexpr CastLine Cistern{"VCCistern","Jack! Those brass covers. Make him stamp his own machinery.","Duchess"};
    inline constexpr CastLine Flow{"VCFlow","Hear that? Water in the pipes, and not a bucket on the stairs.","Keeper"};
    inline constexpr CastLine Crank{"VCCrank","The houses are dry. We'll take turns on the hand crank till morning.","Keeper"};
    inline constexpr CastLine Viewers{"VCViewers","Forty-eight thousand people watched me do that?","Jack"};
    inline constexpr CastLine Crown{"VCCrown","Fourteen million? Oh, good. Someone must have told my groomer.","Duchess"};
    inline constexpr CastLine Wake{"VCWake",
        "Duchess? What did you knock over this time?","Jack"};
    inline constexpr CastLine Lift{"VCLift",
        "That did it. Let's get into the lift.","Jack"};
    inline constexpr CastLine Grate{"VCGrate",
        "Jack. That gap under the grate. I can fit through there.","Duchess"};
    inline constexpr CastLine Chain{"VCChain",
        "A brass ring behind the bars! Pull the little chain by your feet.","Duchess"};
    inline constexpr CastLine Intake{"VCIntake",
        "See those valves, Jack? Let's give them a bath.","Duchess"};
    inline constexpr CastLine Practice{"VCPractice",
        "Welcome to the Spillway. Borrow the gear. The targets get right back up!","Announcer"};
    inline constexpr CastLine Sump{"VCSump",
        "Six waves in the Sump. Survive them all to claim the chest!","Announcer"};
    inline constexpr CastLine Water{"VCWater",
        "All that water and the wheel hasn't moved an inch.","Duchess"};
    inline constexpr CastLine Winch{"VCWinch",
        "Brake's carrying the whole gate. Turn the red wheel first, then trip the brake.","Jack"};
    inline constexpr CastLine Remark{"VCRemark",
        "I waited in that tree for ages. Were you knitting a ladder?","Duchess"};
    inline constexpr CastLine Reply{"VCReply",
        "Duchess? Did you just say that?","Jack"};
    inline constexpr CastLine Form{"VCForm",
        "I did. And I'll sign my own form.","Duchess"};
    inline constexpr CastLine Wait{"VCWait",
        "Duchess? I had you. You were right here.","Jack"};
    inline constexpr CastLine Wheel{"VCWheel",
        "Bearing's seized. See the smoke? The pump drive runs behind that grate.","Jack"};
    inline constexpr CastLine Pass{"VCPass",
        "The car's here. Better get in.","Jack"};
    inline constexpr CastLine Pump{"VCPump",
        "That pump just growled at me. I'm gonna take that as a no.","Jack"};
    inline constexpr CastLine Win{"VCWin",
        "Oh, brilliant! You drained the arena! The eels are going to be furious.","Dungeon intelligence"};

    inline constexpr CastLine Radio01{"VCRadio01","...final service on the river line is running twelve minutes late.","Radio"};
    inline constexpr CastLine Radio02{"VCRadio02","If you're already home, stay there. Temperatures are still falling.","Radio"};
    inline constexpr CastLine Jack01{"VCJack01","Wish somebody would tell the cat.","Jack"};
    inline constexpr CastLine Jack02{"VCJack02","Two seventeen. That's what it said when I put the kettle on.","Jack"};
    inline constexpr CastLine Jack03{"VCJack03","The second hand on my watch isn't moving either.","Jack"};
    inline constexpr CastLine Jack04{"VCJack04","Pocket tester. Only thing in this box I bought new.","Jack"};
    inline constexpr CastLine Jack05{"VCJack05","Hold it over a live panel and it'll show you what each contact feeds.","Jack"};
    inline constexpr CastLine Jack06{"VCJack06","There goes my plan to sleep in tomorrow.","Jack"};
    inline constexpr CastLine Jack07{"VCJack07","Oh, perfect. You can make the jump out, but you can't make the jump back.","Jack"};
    inline constexpr CastLine Jack08{"VCJack08","Stay where you are. I'll come around.","Jack"};
    inline constexpr CastLine Jack09{"VCJack09","My boots are downstairs. Of course they are.","Jack"};
    inline constexpr CastLine Jack10{"VCJack10","Two clogs. One sock. Good enough.","Jack"};
    inline constexpr CastLine Jack11{"VCJack11","Keys. Loose change. A receipt for a bag of cat food.","Jack"};
    inline constexpr CastLine Jack12{"VCJack12","That came from the window.","Jack"};
    inline constexpr CastLine Jack13{"VCJack13","It's below zero. At least grab the jacket.","Jack"};
    inline constexpr CastLine Jack14{"VCJack14","The bulb's still hot. The wire ends halfway through the brick.","Jack"};
    inline constexpr CastLine Jack15{"VCJack15","Looks like somebody sliced it with a razor.","Jack"};
    inline constexpr CastLine Jack16{"VCJack16","That corner was my living room. The neighbors downstairs had a piano.","Jack"};
    inline constexpr CastLine Jack17{"VCJack17","There should be something left. A key. A string. Anything.","Jack"};
    inline constexpr CastLine Jack18{"VCJack18","Little prints. One paw dragging a bit. They go around the planter.","Jack"};
    inline constexpr CastLine Jack19{"VCJack19","You found the only dry spot on the block.","Jack"};
    inline constexpr CastLine Jack20{"VCJack20","She's shaking. I'll stay still and let her come to me.","Jack"};
    inline constexpr CastLine Jack21{"VCJack21","Hey. You're all right. I've got you.","Jack"};
    inline constexpr CastLine Jack22{"VCJack22","Don't look behind us, okay?","Jack"};
    inline constexpr CastLine Service01{"VCService01","Good morning. Your residential district has been retired.","Service"};
    inline constexpr CastLine Service02{"VCService02","Local temperature is unsuitable for your current clothing. Please proceed underground.","Service"};
    inline constexpr CastLine Service03{"VCService03","One unregistered companion detected.","Service"};
    inline constexpr CastLine Jack23{"VCJack23","Who the hell said that?","Jack"};
    inline constexpr CastLine Jack24{"VCJack24","I'm not leaving without her.","Jack"};
    inline constexpr CastLine Jack25{"VCJack25","Somebody scraped the frost off the timetable. Every stop is crossed out.","Jack"};
    inline constexpr CastLine Service04{"VCService04","Replacement transport has been arranged. Thank you for your patience.","Service"};
    inline constexpr CastLine Jack26{"VCJack26","A paper cup still rolling up and down the aisle.","Jack"};
    inline constexpr CastLine Radio03{"VCRadio03","...any operator receiving this, leave your lights on. We're counting the lights.","Radio"};
    inline constexpr CastLine Jack27{"VCJack27","The whole radio's gone dark.","Jack"};
    inline constexpr CastLine Woman01{"VCWoman01","Did you hear the voice too? My brother was fixing a leak in the pump room.","Woman"};
    inline constexpr CastLine Woman02{"VCWoman02","I heard him tapping through the pipes. Nobody believes me.","Woman"};
    inline constexpr CastLine Jack28{"VCJack28","The supply line comes up by my building. I can try there.","Jack"};
    inline constexpr CastLine Woman03{"VCWoman03","Tap his rhythm back. That's how we used to talk through the wall.","Woman"};
    inline constexpr CastLine Woman04{"VCWoman04","It's coming from that pipe by the old foundation. Please hurry.","Woman"};
    inline constexpr CastLine Jack29{"VCJack29","He's there. He answered me. I heard him moving toward the grate.","Jack"};
    inline constexpr CastLine Woman05{"VCWoman05","I knew it. The driver has a bar in the luggage bay. We can get him out.","Woman"};
    inline constexpr CastLine Woman06{"VCWoman06","Here, my staff pass. It'll get you through the public gate. Leave it open for us.","Woman"};
    inline constexpr CastLine Woman07{"VCWoman07","I'm staying. He'd stay for me.","Woman"};
    inline constexpr CastLine Woman08{"VCWoman08","Go on. We'll follow the light.","Woman"};
    inline constexpr CastLine Operator01{"VCOperator01","Train was right above us. One second I could see people in the windows.","Operator"};
    inline constexpr CastLine Operator02{"VCOperator02","Then I could see the mountains through them.","Operator"};
    inline constexpr CastLine Jack30{"VCJack30","The blue light in the tunnel. Was that there before?","Jack"};
    inline constexpr CastLine Operator03{"VCOperator03","No. But the rails used to run to a freight lift.","Operator"};
    inline constexpr CastLine Operator04{"VCOperator04","I'll help her with the grate. Get the lift running.","Operator"};
    inline constexpr CastLine Operator05{"VCOperator05","The woman by the fire won't go. I can't leave her alone here.","Operator"};
    inline constexpr CastLine Jack31{"VCJack31","I should speak to the woman by the fire first.","Jack"};
    inline constexpr CastLine Jack32{"VCJack32","I promised I'd check the pipe. I can tell her if I've changed my mind.","Jack"};
    inline constexpr CastLine Jack33{"VCJack33","Maybe the driver knows where those tracks lead.","Jack"};
    inline constexpr CastLine Jack34{"VCJack34","I serviced this winch in October. It used to go up to the loading dock.","Jack"};
    inline constexpr CastLine Jack35{"VCJack35","That's my punch mark. Two on the left. One in the middle. Three on the right.","Jack"};
    inline constexpr CastLine Jack36{"VCJack36","Something's pulling the cables down. Way down.","Jack"};
    inline constexpr CastLine Jack37{"VCJack37","No wiring diagram. Check the punch marks on the winch.","Jack"};
    inline constexpr CastLine Jack38{"VCJack38","Dead call button. I'll have to bring the car up myself.","Jack"};
    inline constexpr CastLine Keeper01{"VCKeeper01","Please get the drain pump running. Our hands are raw from bailing.","Keeper"};
    inline constexpr CastLine Keeper02{"VCKeeper02","The woman at desk nine sent word. Said you heard her brother through a pipe.","Keeper"};
    inline constexpr CastLine Keeper03{"VCKeeper03","Can you get our drain pump running? The lower houses are taking water.","Keeper"};
    inline constexpr CastLine Jack39{"VCJack39","How are you keeping them dry?","Jack"};
    inline constexpr CastLine Keeper04{"VCKeeper04","Buckets. We pass them up the stairs all night. Look at my hands.","Keeper"};
    inline constexpr CastLine Jack40{"VCJack40","Seized bearing. The pump drive is behind that service grate.","Jack"};
    inline constexpr CastLine Jack41{"VCJack41","Same scorched brass as the lift winch. Something's dragging.","Jack"};
    inline constexpr CastLine Jack42{"VCJack42","That grate's stuck. Water's still getting through.","Jack"};
    inline constexpr CastLine Service05{"VCService05","Welcome, contestant. Merchandise unlocks after your first broadcast.","Service"};
    inline constexpr CastLine Jack43{"VCJack43","Contestant. Sure.","Jack"};
    inline constexpr CastLine Registrar01{"VCRegistrar01","Inside the circle until the light closes. Rule one.","Registrar"};
    inline constexpr CastLine Registrar02{"VCRegistrar02","Public gate. Your two friends are queued at desk nine.","Registrar"};
    inline constexpr CastLine Registrar03{"VCRegistrar03","Maintenance lift. Unusual. Your labor has been noted.","Registrar"};
    inline constexpr CastLine Registrar04{"VCRegistrar04","Registration rule one: stay inside the circle.","Registrar"};
    inline constexpr CastLine Registrar05{"VCRegistrar05","Step out before the light closes and we begin again.","Registrar"};
    inline constexpr CastLine Jack44{"VCJack44","And if I step out twice?","Jack"};
    inline constexpr CastLine Registrar06{"VCRegistrar06","Then you are processed differently. Please stand still.","Registrar"};
    inline constexpr CastLine Keeper05{"VCKeeper05","She found the old release! Mind the wet boards.","Keeper"};
    inline constexpr CastLine Keeper06{"VCKeeper06","You took the weight off the brake! We thought that winch was dead.","Keeper"};
    inline constexpr CastLine Jack45{"VCJack45","Keep the fire going. I'll be back.","Jack"};
    inline constexpr CastLine Jack46{"VCJack46","I'm sorry. I've got to get her out of the cold.","Jack"};
    inline constexpr CastLine Jack47{"VCJack47","There. Four back. Then three more, farther down the line.","Jack"};
    inline constexpr CastLine Jack48{"VCJack48","He's moving. I need to tell her.","Jack"};
    inline constexpr CastLine Service06{"VCService06","Thank you for restoring public access. Your labor has been recorded.","Service"};
    inline constexpr CastLine Registrar07{"VCRegistrar07","Outside the circle. We begin again.","Registrar"};
    inline constexpr CastLine Registrar08{"VCRegistrar08","Jack Mercer. Recorded. Thank you for standing still.","Registrar"};
    inline constexpr CastLine Jack49{"VCJack49","Who's watching all this?","Jack"};
    inline constexpr CastLine Registrar09{"VCRegistrar09","Audience figures are not available at your tier.","Registrar"};
    inline constexpr CastLine Registrar10{"VCRegistrar10","Next, the companion. Hold her still.","Registrar"};
    inline constexpr CastLine Service07{"VCService07","One domestic animal. Recording as personal property of...","Service"};
    inline constexpr CastLine Service08{"VCService08","Property entry cancelled. Duchess registered independently.","Service"};
    inline constexpr CastLine Tree0{"VCTree0","Duchess. I am wearing one sock.","Jack"};
    inline constexpr CastLine Tree1{"VCTree1","Come on. Just a little closer.","Jack"};
    inline constexpr CastLine Tree2{"VCTree2","All right. I'm right here.","Jack"};
    inline constexpr CastLine Tree3{"VCTree3","I've got you.","Jack"};
    inline constexpr CastLine Tree4{"VCTree4","Let's go home, Your Grace.","Jack"};
    inline constexpr CastLine Mark{"VCMark","I'll draw one away. Watch for my blue mark.","Duchess"};
    inline constexpr CastLine Retry{"VCRetry","Step across the arrows. Get out of the violet ring.","Duchess"};
    inline constexpr CastLine Clear{"VCClear","Both down. You can stop swinging now, Jack.","Duchess"};
    inline constexpr CastLine ScoutAward{"VCScoutAward","Duchess found the release. The grate is open. Your invoice has been deleted.","Service"};
    inline constexpr CastLine BrakeAward{"VCBrakeAward","Jack freed the brake. The grate is open. Your invoice has been deleted.","Service"};
    inline constexpr CastLine CoatOn{"VCCoatOn","Jacket equipped. Looking warmer already, Jack.","Registrar"};
    inline constexpr CastLine CoatOff{"VCCoatOff","Jack, your jacket is in inventory. Open it to pause and equip.","Registrar"};
}
