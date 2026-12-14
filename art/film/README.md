# One Frame Ahead

[The clerk](clerk.jpg) is an original generated portrait of a fictional adult, created with OpenAI image generation for the native film shoot. The portrait uses one frontal, evenly lit view. It contains no footage of a live actor.

[The wardrobe helper](../../src/night_uniform.hpp) samples the cheeks, bridge of the nose, lips and brow onto the existing articulated shop clerk. The geometry supplies the eyes, eyelids, ears, hair, glasses and the pose. This directory stays outside the web and native game data packages.

Configure with `-DHARBOUR_FILM_MASTER=ON` and launch from the repository root. The optional `harbour_night_walker` test checks the rear lens distance, the two moving hands on the gallery rail, the first-person reverse to seat 89, the shoulder tapes and the crossing gait. With no portrait file the model uses its original procedural complexion.
