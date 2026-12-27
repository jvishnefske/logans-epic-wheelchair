# Logan's Epic Firetruck Magic Wheelchair 
A collaborative project from [MakeICT](http://makeict.org) and [Magic Wheelchair](https://www.magicwheelchair.org/) to design and build a costume for a wheelchair bound youth.

Progress and other information can be found in the [MakeICT forum](https://talk.makeict.org/t/logans-epic-magic-wheelchair-halloween/1686/187).

## Acknowledgements
The "trick or treat" sound byte is courtesy of Evan Dorsey.

The rest of the sound bytes are modifications of audio from [Freesound.org](https://freesound.org):
* [RutgerMuller](https://freesound.org/people/RutgerMuller/) for the [tire squeal sound](https://freesound.org/people/RutgerMuller/sounds/104026/)
* [Sandermotions](https://freesound.org/people/Sandermotions/) for the [fire-truck siren](https://freesound.org/people/Sandermotions/sounds/377126/)
* [crazymonke9](https://freesound.org/people/crazymonke9/) for the [dog bark](https://freesound.org/people/crazymonke9/sounds/418106/)
## Tests
The sketch logic (`arduino-code/controls`: buttons, lights, sounds and the snorkel) has host-side unit tests in `tests/`, which run it against fake Arduino and Wave Shield libraries:

```sh
cmake -S tests -B build && cmake --build build && ctest --test-dir build
```

CI (`.github/workflows/ci.yml`) also measures their line coverage with gcovr and sends it to SonarCloud.
