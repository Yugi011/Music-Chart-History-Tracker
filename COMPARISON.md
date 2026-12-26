
# Container Comparison

**CCOM 4005 - Project 3: Music Chart History Tracker**  
Adrian G. Irizarry Delgado and Janiel A. Guzman Garcia

---

## 1. Why each index uses the container it does

ChartTimeline uses a `std::map` because its operations frequently depend on dates being maintained in chronological order. The program needs to retrieve weeks within a date range, find the nearest week on or after a given date, access the first and last weeks, and iterate through all weeks in chronological order. A hash table would not maintain this ordering, making these operations less efficient or requiring additional work. SongIndex uses a `std::unordered_map` because its main purpose is to perform exact lookups using a `SongKey`, which consists of both the song title and artist. It also uses a second index, `byArtist`, to efficiently find songs by artist. However, searching by title alone requires scanning all 395 songs because a hash table cannot directly answer a partial-key question.

## 2. Something a hash table cannot do: `nearest_week_on_or_after` on an `unordered_map`

If `weeks` were an `unordered_map`, implementing `nearest_week_on_or_after` would require examining every stored date to find the earliest week that is greater than or equal to the requested date. This is because a hash table does not maintain its keys in chronological order. The method would take O(N) time, compared to O(log N) using `lower_bound` on the ordered `std::map`. The ordered tree makes this operation more efficient because its keys are already sorted.

## 3. Ordering: free versus paid

`all_weeks()` returns sorted output because ChartTimeline uses a `std::map`, which automatically maintains its keys in sorted order. Therefore, iterating through the container produces the weeks chronologically without requiring an additional sorting operation.

On the other hand, `all_songs()` returns songs in no particular order because SongIndex uses a `std::unordered_map`. Its contract specifically does not require sorted output. Whenever another operation needs ordered results, such as `songs_by_artist`, `collaborators_of`, `ask_song`, or the benchmark, it must collect the results and use `std::sort` afterward. This means each operation pays the O(n log n) sorting cost independently.

This demonstrates that choosing a container should depend on how its data will be accessed. An ordered container is useful when sorted traversal is frequently needed, while a hash table is more suitable when fast individual lookups are the priority. However, options 8 and 9 are examples where neither container provides a significant advantage because rankings require collecting the songs and sorting them regardless of the underlying container.

## 4. Option 10, two eras

Both outputs are copied from our program (menu option 10).

### 2000-01-01 to 2004-12-31

```text
  GENRE BREAKDOWN, 2000-01-01 to 2004-12-31
  261 weeks, 5220 chart entries
  ========================================================

  SHARE OF THE CHART
  --------------------------------------------------------
    Salsa               2066   39.6%  ###################
    Pop Latino          1006   19.3%  #########
    Merengue             807   15.5%  #######
    Reggaeton            539   10.3%  #####
    Rock Alternativo     407    7.8%  ###
    Bachata              289    5.5%  ##
    Cristiana            106    2.0%  #

  BIGGEST HIT IN EACH GENRE
  (statistics are LIFETIME, not limited to this range)
  --------------------------------------------------------

  Bachata
    Ojalá Que Llueva Café           Juan Luis Guerra
    peak #1, 14 weeks there, 114 weeks on chart

  Cristiana
    Te equivocaste                  Manny Montes
    peak #1, 6 weeks there, 96 weeks on chart

  Merengue
    Luna Llena                      Elvis Crespo
    peak #1, 22 weeks there, 272 weeks on chart

  Pop Latino
    Como Antes                      Ednita Nazario
    peak #1, 14 weeks there, 158 weeks on chart

  Reggaeton
    Yo Voy                          Zion & Lennox
    peak #1, 23 weeks there, 151 weeks on chart

  Rock Alternativo
    Salimos de Aquí                 Fiel a la Vega
    peak #1, 9 weeks there, 101 weeks on chart

  Salsa
    Casi un Hechizo                 Jerry Rivera
    peak #1, 20 weeks there, 142 weeks on chart
```

### 2020-01-01 to 2025-12-27

```text
  GENRE BREAKDOWN, 2020-01-01 to 2025-12-27
  313 weeks, 6260 chart entries
  ========================================================

  SHARE OF THE CHART
  --------------------------------------------------------
    Reggaeton           1965   31.4%  ###############
    Trap Latino         1733   27.7%  #############
    Urbano               881   14.1%  #######
    Pop Latino           551    8.8%  ####
    Salsa                417    6.7%  ###
    Bachata              389    6.2%  ###
    Cristiana            288    4.6%  ##
    Merengue              36    0.6%  

  BIGGEST HIT IN EACH GENRE
  (statistics are LIFETIME, not limited to this range)
  --------------------------------------------------------

  Bachata
    Ojalá Que Llueva Café           Juan Luis Guerra
    peak #1, 14 weeks there, 114 weeks on chart

  Cristiana
    ABCD                            Daddy Yankee & Alex Zurdo
    peak #1, 10 weeks there, 22 weeks on chart

  Merengue
    A Pedir Su Mano                 Juan Luis Guerra
    peak #1, 9 weeks there, 110 weeks on chart

  Pop Latino
    Corazón en la Maleta            Luis Fonsi
    peak #1, 17 weeks there, 105 weeks on chart

  Reggaeton
    Es un Secreto                   Plan B
    peak #1, 30 weeks there, 124 weeks on chart

  Salsa
    Celos                           Marc Anthony
    peak #1, 8 weeks there, 78 weeks on chart

  Trap Latino
    Callaíta                        Bad Bunny
    peak #1, 11 weeks there, 84 weeks on chart

  Urbano
    Ahora Me Llama                  Karol G
    peak #1, 12 weeks there, 74 weeks on chart
```

### What the two eras show

The two outputs show a significant change in the distribution of music genres on the chart between 2000–2004 and 2020–2025.

During 2000–2004, Salsa dominated the chart with 39.6% of all entries, followed by Pop Latino at 19.3% and Merengue at 15.5%. Reggaeton represented only 10.3% of the chart.

By comparison, during 2020–2025, Reggaeton became the leading genre with 31.4%, followed closely by Trap Latino at 27.7%. Urbano also represented a significant portion at 14.1%. Salsa, which previously dominated the chart, decreased to only 6.7%, while Merengue dropped to just 0.6%.

One interesting observation is that Salsa went from representing almost 40% of the chart to less than 7%, while Reggaeton and Trap Latino became much more prominent. Another interesting detail is that `Ojalá Que Llueva Café` by Juan Luis Guerra appears as the biggest Bachata hit in both periods.

Option 10 needs both the timeline and SongIndex because they provide different information. The timeline determines which weeks belong to the selected date range and counts the chart entries by genre. However, identifying the biggest hit in each genre requires lifetime statistics, such as the the best (lowest numbered) peak position and the number of weeks spent at that position. A single `ChartEntry` only contains information about one song in one week, so these statistics must come from `get_stats`, which gathers information across the song's entire chart history. Using both sources allows the program to combine date-specific genre information with lifetime song statistics.

An important caveat is that the dates and chart positions in this project are simulated data, so the results cannot be treated or cited as actual historical chart records. Additionally, the genre percentages represent the share of chart entries within each selected period, not necessarily overall music consumption or popularity among listeners. The biggest-hit statistics are also lifetime statistics, meaning a song can appear as the biggest hit in an era even if its peak performance or most successful period occurred outside that date range.

Finally, since Option 10 only works with approximately nine genres, using a `std::map` or `std::unordered_map` for the genre counts would make no measurable performance difference. The number of genres is small enough that the choice of container is not important for this operation.
