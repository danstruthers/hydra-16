## The properties of a look

Each entry is a property that `~look(...)` can have (`look`, above). Lengths are whole numbers of lines and columns. The
colours and the text's styles can't be seen in what these examples print.

## align

A property: where the text goes in its lines.

#### Syntax

```text
align: left
align: centre
align: right
```

#### Description

`left` is what there is without it. It counts for the text of the element and for the paragraphs straight inside it,
not for blocks deeper in.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: h1, like: h1, align: centre)}~h1{The end}' >p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

                                  The end
                                  =======

```

## columns

A property: how many blocks to a row, in a `flow: grid`.

#### Syntax

```text
columns: number
```

#### See also

`flow` has an example.

## edge

A property: a line round a block, or beside it.

#### Syntax

```text
edge: none
edge: line [colour]
edge: double [colour]
edge: bar [colour]
```

#### Description

`line` and `double` go all the way round, and take a line above and below and a column at each side. `bar` is down the
left side alone, and takes two columns. Without a colour, the edge has that of the element's own text.

`textsurf` makes edges of `+`, `-`, `|` and `=`. `surf` draws them as lines; its `double` is one bright line.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: x, kind: block, edge: line)' >p.idml
% echo '~look(name: y, kind: block, edge: double, width: 20)}' >>p.idml
% echo '~x{One line}~y{Two lines}' >>p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

+--------------------------------------------------------------------------+
|One line                                                                  |
+--------------------------------------------------------------------------+
+==================+
|Two lines         |
+==================+

```

## flow

A property: how the blocks in a block are laid out.

#### Syntax

```text
flow: down
flow: across
flow: grid
flow: table
```

#### Description

| Value | The blocks go |
|---|---|
| `down` | One under another, as they do without it |
| `across` | Side by side, all in one row |
| `grid` | Side by side, in rows of `columns` (2, if it isn't given) |
| `table` | As a table's: the blocks are rows, and the blocks in them cells |

`share` divides the width, and `gap` is the space between. If one of the blocks would have fewer than 16 columns,
`across` and `grid` go down instead.

#### Notes

A new name's look starts as an inline element's: give it `kind: block` too, or it has no flow.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: two, kind: block, flow: grid, columns: 2, gap: 4)}' >p.idml
% echo '~two{~p{Ants}~p{Bees}~p{Crabs}~p{Ducks}}' >>p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

Ants                                    Bees

Crabs                                   Ducks

```

## gap

A property: how many columns there are between blocks side by side.

#### Syntax

```text
gap: columns
```

#### Description

None, if it is left out. A `table`'s own look has 2.

#### See also

`flow` has an example.

## ink

A property: the colour of the text.

#### Syntax

```text
ink: colour
```

#### Description

*colour* is one of the sixteen, a number, `#` and six hex digits in quotes, or a name from a palette (`palette`, above).
Elements inside have the same ink, unless they have one of their own.

#### See also

`paper`, `palette`.

#### Example

```text
~look(name: warning, like: quote, ink: alarm)
```

## kind

A property: whether an element is a block.

#### Syntax

```text
kind: block
kind: inline
kind: none
```

#### Description

`block` starts on a line of its own, `inline` is part of the line, and `none` isn't shown at all. A look that says
nothing is `inline`, unless it is `like` a block's.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: note, kind: block, space: 1)~look(name: secret, kind: none)}' >p.idml
% echo 'One ~note{two} three ~other{four}~secret{five}.' >>p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

One

two

three four.

```

## lines

A property: whether the text's own lines are kept.

#### Syntax

```text
lines: wrap
lines: kept
```

#### Description

`wrap` makes the text into lines as wide as there is room for. `kept` leaves its lines and spaces as they are in the
page, as `pre` does.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: poem, kind: block, lines: kept)}' >p.idml
% echo '~poem{Tyger Tyger,' >>p.idml
% echo '   burning bright}' >>p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

Tyger Tyger,
   burning bright

```

## marks

A property: what is put before each of the blocks in a block.

#### Syntax

```text
marks: none
marks: number
marks: "text"
```

#### Description

`number` counts them: `1. `, `2. ` and so on. Any other text, of 8 characters at most, is put before each. Their other
lines are moved in as far as the mark is wide.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: list, like: list, marks: "-> ")}' >p.idml
% echo '~list{~item{North}~item{South}}' >>p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

-> North
-> South

```

## pad

A property: room inside a block, between its edge and what's in it.

#### Syntax

```text
pad: lines
pad: lines columns
```

#### Description

*lines* above and below, and *columns* at the left and the right, 20 of each at most. One number alone is both: `pad: 1`
is a line and a column. It has the block's own `paper`.

#### See also

`space`, for the room outside.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: box, kind: block, edge: line, pad: 1 4, width: 30)}~box{Room to breathe}' >p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

+----------------------------+
|                            |
|    Room to breathe         |
|                            |
+----------------------------+

```

## paper

A property: the colour behind the text.

#### Syntax

```text
paper: colour
```

#### Description

A block's paper fills it, its `pad` too. An element without a paper shows what is behind it. Give an `ink` with it: the
reader's own might not be seen on your paper.

#### See also

`ink`, `palette`.

#### Example

```text
~look(name: sign, kind: block, ink: black, paper: bright-yellow, pad: 1 2)
```

## rule

A property: a character repeated under a block's last line, as far as that goes.

#### Syntax

```text
rule: character
```

#### Description

One character, and only one. An attribute is taken as it stands, so a `~` isn't doubled in it.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: h2, like: h2, rule: ~)}~h2{Waves}' >p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

Waves
~~~~~

```

## share

A property: how blocks side by side divide the width.

#### Syntax

```text
share: number number ...
```

#### Description

A number for each: with `share: 2 1` the first is twice as wide as the second. Without it they are all the same.

#### See also

`flow`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: c, kind: block, flow: across, share: 3 1)}' >p.idml
% echo '~c{~quote{The wide one}~quote{The other}}' >>p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

| The wide one                                            | The other

```

## space

A property: room outside a block.

#### Syntax

```text
space: lines
space: lines columns
```

#### Description

*lines* above and below, and *columns* at the left and the right, 20 of each at most. Between two blocks there is the
larger of their spaces, not both. The lines at the start and the end of what a block is in are left out, and so are those of
a list in another list: of a block with `marks` in one that has them.

#### See also

`pad`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: far, kind: block, space: 2 6)}~p{Near}~far{Far}~p{Near}' >p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

Near


      Far


Near

```

## text

A property: the text's style.

#### Syntax

```text
text: style ...
```

#### Description

*style* is any of `bold`, `dim`, `italic`, `underline`, `blink`, `reverse`, `hidden` and `strike`, with spaces between.
They add to those of the elements outside. `plain`, first or alone, ends those from outside.

The entry for `b` says how each is shown on a screen that hasn't got it.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~look(name: a, text: hidden)~look(name: a, when: pressed, text: plain)}' >p.idml
echo 'Which month has 28 days? ~a{All of them.}' >>p.idml
echo 1 >cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~look(name: a, text: hidden)~look(name: a, when: pressed, text: plain)}' >p.idml
/ram> echo 'Which month has 28 days? ~a{All of them.}' >>p.idml
/ram> echo 1 >cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

Which month has 28 days?             [1]


> 1

file!/ram/p.idml

Which month has 28 days? All of them.[1]

```

## width

A property: how wide a block is.

#### Syntax

```text
width: columns
width: part/whole
```

#### Description

A number of columns, or a part of the room there is: `1/2`. Without it, a block is as wide as what it is in.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: x, kind: block, edge: line, width: 1/4)}~x{A quarter}' >p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

+-----------------+
|A quarter        |
+-----------------+

```
