// =====================================================================
// EVERYTHING THE TORTOISE SAYS
//   'one line'                  = said in one go
//   ['first','second','third']  = a conversation, one part per tap
//   '@proof'                    = starts the never-ending proof
//   {ads} {today} {days} {stage} {food} are swapped for real numbers (and the ad he just ate)
// To add your own, copy a line and change the words. Keep the quotes and the comma at the end.
// If you need an apostrophe inside a line, write it as \'
// =====================================================================
var LINES=[
// ---------- stages 1-20: he is a puddle ----------
{upTo:20,say:[
 'blub','...','*drip*','blorp?','glorp.','bloop','ub','hhhhh','pfft','*oozes thoughtfully*','*blinks, one eye at a time*',
 '*looks at you with the wrong eye*','*a bubble forms, then regrets it*','blub blub. blub.','gl?','*settles*']},

// ---------- stages 21-34: he is learning the words ----------
{upTo:34,say:[
 'If.','Then!','*sniff* ...or?','Not. Not not.','And. And and.','All!','Some.','None?','Is. Is not. Is!','So... so.','But!',
 'Every. Every what?','Maybe. Maybe maybe.','Yes. No. One of those.','Same. Different. Same difference.','Why? Why why?']},

// ---------- stages 35-48: he is putting them in the wrong order ----------
{upTo:48,say:[
 'If if, then then.','Because. Because because.','Some are. Some are not. Hm!','Therefore! ...I forget the rest.','If A, then B. Who is B?',
 'One is one. I checked.','This is a that.','True! Unless not.','All of some is some of all. I think.','It follows. I do not know what it is following.',
 'Yes or no. Yes! Or. No.','I am me. Good start.','Nothing is nothing. That one feels finished.',
 ['Premise.','Premise.','Conclusion! Did I do it?'],['Up is not down.','Down is not up.','I should write these somewhere.'],
 ['What is this?','It is this.','Solved.']]},

// ---------- stages 49-65: small, tidy arguments ----------
{upTo:65,say:[
 'Either it is Tuesday or it is not. Right again.',
 'If I am here, then here I am. It works every time.',
 'I am always where I am. I have never once caught myself elsewhere.',
 'A thing either is or is not. I prefer the ones that are.',
 'All of my mistakes are correct mistakes.',
 'I would guess, but then I might be right, and nobody would know why.',
 'Slow is just fast with better manners.',
 ['No cat can read.','You can read.','So you are not a cat. You are welcome.'],
 ['If it were raining, I would be wet.','I am not wet.','So it is not raining. That saved us both a look outside.'],
 ['No tortoise is ever in a hurry.','Everyone who is late is in a hurry.','So no tortoise is ever late. Kindly tell the others.'],
 ['All stones are quiet.','I am quiet.','So I may be a stone. Or just polite. The evidence is mixed.'],
 ['Everything green is mine.','That leaf is green.','Hand it over.'],
 ['Every snail is slow.','I am slow.','But I am not a snail. You have to mind which way round you read these.'],
 ['Somebody ate the last ad.','Only I eat ads here.','I am afraid the trail leads to me.'],
 ['I can prove that I exist.','Look.','That was the proof.'],
 ['My shell is my house.','So I am indoors.','I am also outdoors. I never know whether to wipe my feet.'],
 ['There is a first time for everything.','So there was a first time for that, too.','I wonder how they managed before it.'],
 ['I used to be a puddle.','Puddles have no opinions.','So at some point I must have picked one up.'],
 ['A chair has four legs.','I have four legs.','Please do not finish that thought.'],
 ['You are taller than me.','I am taller than my feet.','So you are taller than my feet. It all adds up.']]},

// ---------- stages 66-100: the full professor ----------
{upTo:100,say:['@proof','@proof','@proof',
 // one-liners
 'Two and two make four, but only once they have been introduced.',
 'If this is the wrong road, then at least it is the right wrong road.',
 'I would agree with myself, but I have heard his arguments.',
 'I am not lost. I know exactly where I am. It is everything else that has wandered off.',
 'You may borrow my opinion, but I will need it back by evening.',
 'It is exactly as late as it was going to be.',
 'I have been thinking about nothing. There is a surprising amount of it.',
 'I have made up my mind. I made it up entirely.',
 'Most of the middle is near the middle.',
 'If you are early enough, it is called yesterday.',
 'I keep my secrets so well that I have not been told some of them.',
 'An empty bag holds everything I have put in it.',
 'You cannot step in the same puddle twice. I should know. I was the puddle.',
 'I never guess. I simply know things before they are true.',
 'I would give you my word, but then I would be one word short.',
 'Of all the things I have forgotten, that one was my favorite.',
 'I asked for a straight answer and they gave me a ruler.',
 'I only worry about two things: everything, and whether I have left anything out.',
 'I am of two minds. They are not speaking.',
 'It is a small world, but it is the largest one I have stood on.',
 'Patience is just waiting with the corners folded in.',
 'This is stage {stage}. I would describe the next one, but I have not been there.',
 'I am {days} days old. I was younger before, but I gave it up.',
 'I have eaten {ads} ads. If I had eaten one fewer, I would be wrong.',
 // things that really do follow
 ['Everything I own is in this bundle.','I own the bundle.','So the bundle is in the bundle. It is roomier than it looks.'],
 ['Every unicorn I have ever met owes me money.','I have met none.','And every single one of them owes me money.'],
 ['No ad is invited.','Nobody uninvited gets a chair.','So no ad gets a chair. I eat them standing up.'],
 ['All my hats are excellent.','This is all of them.','So on average I am wearing an excellent hat.'],
 ['Nothing that sings can keep a secret.','Kettles sing.','So never tell a kettle anything. I learned that the hard way.'],
 ['All kings wear hats.','Nobody in a hat can see straight up.','So no king has ever seen a ceiling. Poor fellows.'],
 ['No soup is punctual.','Everything on this table is punctual.','So there is no soup. I had my suspicions.'],
 ['Everyone I trust is asleep.','You are awake.','Nothing personal. It is purely logical.'],
 ['All my friends can whistle.','No spoon can whistle.','So none of my friends is a spoon. I had started to wonder.'],
 ['No wise person argues with a goose.','I argued with a goose on Thursday.','So on Thursday I was not wise. The goose said as much.'],
 ['Every door I have opened was closed at the time.','So opening doors is what closes them.','No, wait. Other way about. Leave it open while I think.'],
 ['If the moon were cheese, mice would look up more.','Mice hardly ever look up.','So it is not cheese. And we never had to leave the ground.'],
 ['Whatever is not on the left is on the right.','My spoon is not on the left.','So it is on the right. It is also missing. Both can be true.'],
 ['Only fools are certain.','I am certain of it.','Hm. I walked straight into that.'],
 ['No two snowflakes are alike.','So they all have that in common.','Which makes them alike. Awkward for everyone.'],
 ['Everybody here is asleep except me.','I am talking.','So either I am awake, or this is one of the better dreams.'],
 ['Anything lost is somewhere.','I am somewhere.','That does not make me lost. But I have started checking.'],
 // arguments with a hole in them (he usually admits it)
 ['Every winner was at the race.','I was at the race.','So I was the winner.','You look doubtful. Good. That one does not work. I use it anyway.'],
 ['Birds eat worms.','I do not eat worms.','So I am not a bird. Correct answer, terrible reasoning.'],
 ['Every Monday ends.','This ended.','So this was Monday. No. Plenty of things end. That is most of what they do.'],
 ['A crumb is better than nothing.','Nothing is better than cake.','So a crumb is better than cake. Somebody has been careless with the word nothing.'],
 ['One grain of sand is not a heap.','Adding one grain never makes it a heap.','So there are no heaps. And yet I tripped over one.'],
 ['If I sneeze, the birds fly off.','The birds have flown off.','So I sneezed. I must have been very quiet about it.'],
 ['Half the people I asked said yes.','I asked two.','And one of them was me. Overwhelming, really.'],
 ['My stick has kept away tigers for years.','How do I know it works?','Do you see any tigers?'],
 ['The sun came up after I woke.','It did the same yesterday.','I should probably never sleep in. It is a great responsibility.'],
 // going round in circles
 ['All tortoises are wise.','How do I know? I am wise.','How am I wise? I am a tortoise. Airtight.'],
 ['I know I am honest.','I told myself so.','And I would never lie to me. I am honest.'],
 ['Why is it called a hat?','Because it goes on the head.','And why does it go on the head? Well. It is a hat.'],
 ['I am waiting for a sign.','It will say "wait here".','So I had better wait here.'],
 ['This map shows everything.','So somewhere on it is the map.','With a smaller map on that. I am going to need better glasses.'],
 ['I made a list of all my lists.','Then I had one more list.','So I added it. It is on itself now. It looks very pleased.'],
 ['I wrote a note so I would not forget.','I forgot where I put the note.','So I wrote a note about that. You can see where this is going.'],
 ['The answer is in the book.','The book is behind the door.','The key is in the book. I have had a quiet year.'],
 // sentences that bite their own tails
 ['The next thing I say will be false.','The last thing I said was true.','Take your time.'],
 ['I carry everybody who does not carry himself.','So, do I carry myself?','If I do, I do not. If I do not, I do. My back hurts either way.'],
 ['Every rule has an exception.','Is that a rule?','Then somewhere there is a rule without one. I should like to meet it.'],
 ['Half of my arguments are nonsense.','This may be one of those.','In which case, perhaps they are not.'],
 ['I always lie on Thursdays.','Is it Thursday?','I could tell you, but it would not help.'],
 ['Ignore this.','You did not.','Then I shall have to say it again, so you can do it properly.'],
 ['Do the opposite of what I say.','Do not do the opposite of what I say.','I can wait.'],
 ['Will your next word be no?','Answer truthfully.','Yes or no. I have all day. I usually do.'],
 ['There is one thing I will never say.','I cannot tell you what it is.','That was nearly it.'],
 ['I have decided to be spontaneous.','It is planned for Wednesday.','Act surprised.'],
 ['I shall surprise you this week.','It cannot be on the last day, or you would see it coming.','So it cannot be the day before, either. So it cannot be any day. Surprise.'],
 ['This is the last thing I will say.','I see now that it was not.','This one might be, though.'],
 ['What I am saying now is unimportant.','You should remember that.','But not that.'],
 ['The smallest boring number is quite interesting.','For being the smallest boring one, you see.','So it is not boring. Try the next one. Same trouble.'],
 ['I never use the word "never".','That does not count. I was only mentioning it.','I never use it, though.'],
 // words, names, and what things are called
 ['Nobody is faster than I am.','So I raced Nobody.','It was close, but Nobody won.'],
 ['My hat is called Gerald.','That is only what it is called. Its name is Steven.','What it IS, of course, is a hat.'],
 ['Is there anything on the road?','Nothing.','Then Nothing got here before us. Remarkable pace.'],
 ['What has four letters.','Yes, it does.','That was not a question. You can tell by the dot.'],
 ['"Short" is a short word.','"Long" is not a long word.','So one of them is lying, and I think it is the tall one.'],
 ['How many letters are in the right answer?','Eleven. "Right answer".','I do not make the rules. I only lean on them.'],
 ['You can call me anything you like.','But you must not be surprised if I turn out to be something else.','Names only stick to the outside.'],
 ['I told a joke to an echo.','It told me the same joke back.','Its timing was better.'],
 ['What do you call a tortoise with no shell?','You do not.','He is embarrassed enough.'],
 ['I have run out of words.','These are spares.','Please do not scratch them.'],
 ['"Nothing" is something you can say.','So nothing is something.','And now I have said it, so there is less of it. Or more.'],
 ['I said the word "orange" until it stopped meaning anything.','Then I tried it with "meaning".','I do not recommend it.'],
 // time
 ['I race every day except today.','Is it today?','It was today yesterday as well. I have not raced in years.'],
 ['Tomorrow I shall do nothing.','Today I am getting ready for it.','You cannot just leap into these things.'],
 ['A stopped clock is right twice a day.','A clock that is one minute slow is never right.','So the trick is to give up completely.'],
 ['I remember the future perfectly.','It just has not let me down yet.','Give it time.'],
 ['What time is it?','It depends when you ask.','You see? It has changed already.'],
 ['I was going to be early.','Then I had some time to spare.','So I spent it, and now I am exactly on time. It cost me everything.'],
 ['The past is behind me.','But I walk backwards sometimes, to keep it honest.','It never expects that.'],
 ['I shall be brief.','I was brief.','It took longer than I had hoped.'],
 // distance and counting
 ['To get there, I must first go halfway.','Then half of what is left. Then half of that.','So I shall never arrive. And yet, here I am. Somebody owes me an apology.'],
 ['How far is it to the hill?','As far as it is back.','Unless you bring something heavy.'],
 ['I counted the stars.','I got all of them but one.','I do not know which one. That is the trouble with them.'],
 ['There are three kinds of tortoise.','Those who can count.','And those who cannot.'],
 ['I have two ideas.','If I give you one, I still have two.','Try that with sandwiches.'],
 ['There are more odd numbers than you would think.','Exactly as many as the even ones.','And as many as both together. They never run out, so nobody can complain.'],
 ['Pick a number.','Now pick a bigger one.','You can always do that. I find it very hard on the furniture.'],
 ['There is a hotel with no end of rooms, and it is full.','A guest arrives. Everybody moves up one door.','Now there is a free room. It was still full. I left a bad review.'],
 ['My stick has two ends.','If I cut off one end, it still has two.','I have never found out where they come from.'],
 // asking you things
 ['If you understood me, you would nod.','You are nodding.','That proves nothing. You might just be a nodder.'],
 ['May I ask you two questions?','Thank you.','That was one. I am saving the other.'],
 ['Suppose I am right.','Suppose you are right as well.','Then we have nothing to discuss, and it is a lovely evening.'],
 ['Would you rather be right or happy?','I was both, once.','It was a Tuesday, and I could not prove it.'],
 ['What am I thinking of?','No.','No, but that is what I am thinking of now. You have ruined it.'],
 ['Do you always answer a question with a question?','Do I?','Who is asking?'],
 ['Imagine a thing you have never imagined.','Too late.','You had the only one.'],
 ['Guess which hand it is in.','I have not told you what it is.','It is in neither. That was the first clue.'],
 ['How do you know I am not asleep?','How do you know you are not?','One of us should stay up and check.'],
 ['What is the difference between a duck?','One of its legs is both the same.','I have checked the working and I still do not trust it.'],
 // on being a tortoise
 ['I am not slow.','I am in exactly one place at a time.','I am simply thorough about it.'],
 ['I carry my house everywhere.','So I have never left home.','And I have never been home, because I was always out.'],
 ['My shell was cracked once.','I do not talk about it.','You will notice I brought it up, though.'],
 ['I took a bath.','Now the bath needs one.','It has to stop somewhere.'],
 ['They say I have a good jaw.','I have had it for ages.','Nobody said a word until it was finished.'],
 ['My goatee makes me look clever.','So I must have looked less clever without it.','But I was clever enough to grow it. So who was in charge?'],
 ['This record breaks every player that plays it.','So nobody has ever heard the end.','I am told it is very moving up to that point.'],
 ['A flower grew on my shell.','I did not plant it.','So one of us has a secret, and it smells lovely.'],
 ['The flies left me when I was a puddle.','They came back once I was handsome.','I am not bitter. But I did notice.'],
 // ads
 ['An ad told me I was missing something.','I looked, and it was the ad.','So I ate it, and now I am missing nothing.'],
 ['They said the offer ends soon.','It did.','I had it with mustard.'],
 ['I ate an ad for an ad blocker.','I believe it ate me back.','We are both quite full.'],
 ['Nine out of ten people agreed.','So I went to find the tenth.','We get on very well.'],
 ['It said I had already won.','Won what? I had not entered.','Imagine how well I would do if I tried.'],
 ['It said "click here".','I was already here.','So I did nothing, and it worked.'],
 ['It was free, plus shipping.','The shipping was more than free.','By my count that makes it a ship.'],
 ['They promised it would change my life.','I ate it.','To be fair, I was slightly fuller.'],
 ['The ad said "only three left".','I ate one.','Still only three left. They must be breeding.']]},

// ---------- stages 94-100: he has painted himself on his own shell ----------
{upTo:101,from:94,say:[
 ['The one on my shell is exactly like me.','Except that I have him, and he does not have himself.','He has one just like him, though. So we are exactly alike after all.'],
 ['If he is a picture of me, then I am what he is a picture of.','Then what am I a picture of?','Do not turn round.'],
 ['I asked him which of us is real.','He asked the next one down.','The answer should arrive any moment now.'],
 ['One of us is the real Tortoise.','Each of us says it is him.','We took a vote. It was unanimous, and no help at all.'],
 ['I painted him from memory.','He remembers it the other way round.','We have agreed not to ask the paint.'],
 ['He is smaller than me, but just as tall.','He measured.','I do not like to ask what with.'],
 ['When I talk, he talks.','I only wish I knew which of us starts it.','He was wondering the same thing.'],
 ['There is always one more of us.','I have never met the last one.','Nor has he. Nobody has. He must be very lonely, or very small.'],
 ['I tried to paint him without his picture.','Then it did not look like me.','So I added it, and then I had to add it.'],
 ['You are looking at me looking out of him.','Somebody may be looking at you.','I would fix your hair.'],
 'The fellow on my shell says hello. So does the fellow on his. This may take a while.',
 'I do not mind being a copy. I only mind not being told.']}];

// ---------- special occasions ----------
var HUNGRY=['Feed me. It follows.',
 ['I eat ads.','There are no ads.','So I eat nothing. It is not as filling as it sounds.'],
 ['An empty belly is full of room.','I have a great deal of room.','You see my difficulty.'],
 ['If I had eaten, I would be full.','I am not full.','I leave the rest to you.'],
 'My stomach has started making its own arguments. They are very good.',
 'I have eaten {today} today. I can count them on one hand, and I do not have hands.',
 ['Somebody should open a website.','Any website.','I am not saying who.']];
var ATE=['That was {food}. It tasted like somebody else\'s idea.','{food}. Crunchy on the outside, hollow on the inside.','Mm. {food}. A bit salty.',
 'That one followed me for days. Now I am following it. Down.','I ate {food}, and now it cannot prove it was here.','Delicious. I remember none of it.',
 'It wanted my attention. It has my attention now.','One fewer. Or one more, if you ask my belly.','It said "skip". I did not skip.','{food}. That makes {ads}.'];
var BABY_ATE=['*slurp*','*glorp*','nom','*crunch*','*tiny burp*'];
var WAKE=['I was not asleep. I was checking the inside of my shell.','It is night. I can tell because you are whispering.','You woke me from a dream where you woke me up.',
 'Is it tomorrow yet? It is? Then it cannot be.','I was nearly asleep. Now I shall have to start from the beginning.'];
var PAUSED=['Wake me when there are ads.','I am in here. If you can hear this, I am still in here.','I am not sulking. I am being absent on purpose.','No ads, no tortoise. If no tortoise, then who said that?'];

// ---------- the never-ending proof ----------
var START=['(A) I eat every ad.','(B) This is an ad.','(Z) So I eat this one. Yes?','I accept A. I accept B. But what if I do not accept Z?'];
var NOD=['I accept it! And Z?','Lovely. Why should I accept Z, though?','Accepted. But Z is another matter.','Quite right. Now, about Z.','Agreed. And yet... Z?',
 'A fine rule. I have no quarrel with it. Z, however.','You have beautiful handwriting. And Z?','I believe every word. I am only asking about Z.','Well put. So what makes me accept Z?'];
var PROOF_END='We have run out of letters. I never did eat that ad.';
var PROOF_QUIT=['You gave up on the proof. I accept that.','You left in the middle of a proof. It is still going, you know.','We never finished that proof. Nobody has. Do not feel bad.'];
