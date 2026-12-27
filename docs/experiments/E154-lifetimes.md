# E154 — how long legions last

## Big run (first machine)

Every seat the plain player, `ai+r+h`, on 64 rollouts, 3,000 games each, `--lifetimes`, build d803520,
03:37 to 04:23 UTC 27 Dec, 192 threads: 1,191 s for three players, 1,575 s for four. The two tables as printed
(legion-turns, then the share gone by the player's next turn):

3 players:

      legions gone by their player's next turn (legion-turns, share gone): points against the strongest enemy legion's, by the player's turn
      other   under 0.5     turns 1-5    8256   8.0%  6-10   74279  10.5%  11-20  110308  11.3%  21 on   62492   8.0%
      other   0.5 to 0.8    turns 1-5   12686   1.4%  6-10   22059   6.1%  11-20   82407   7.6%  21 on   68638   5.7%
      other   0.8 to 1.25   turns 1-5   31436   1.3%  6-10   26933   4.1%  11-20   47297   5.5%  21 on   45521   4.0%
      other   over 1.25     turns 1-5      47   0.0%  6-10     214   0.5%  11-20     982   1.0%  21 on    3360   0.7%
      Titan's under 0.5     turns 1-5      53   0.0%  6-10     467   4.3%  11-20    1716   5.7%  21 on    1726   4.5%
      Titan's 0.5 to 0.8    turns 1-5   11822   0.7%  6-10    8079   3.1%  11-20   12242   4.0%  21 on   10103   2.4%
      Titan's 0.8 to 1.25   turns 1-5   32615   0.6%  6-10   32151   1.4%  11-20   44500   1.6%  21 on   31700   0.9%
      Titan's over 1.25     turns 1-5      86   1.2%  6-10     572   0.2%  11-20    2576   0.2%  21 on    4590   0.0%
      draws 3.1%, unfinished after 600 turns 0.0%

4 players:

      legions gone by their player's next turn (legion-turns, share gone): points against the strongest enemy legion's, by the player's turn
      other   under 0.5     turns 1-5    9348  10.0%  6-10   88230  13.2%  11-20  136971  13.4%  21 on   89753   9.0%
      other   0.5 to 0.8    turns 1-5   21631   1.7%  6-10   26230   7.1%  11-20   89712   9.1%  21 on   89532   6.3%
      other   0.8 to 1.25   turns 1-5   37157   1.6%  6-10   32362   4.9%  11-20   48201   6.6%  21 on   53128   4.3%
      other   over 1.25     turns 1-5       1   0.0%  6-10      86   2.3%  11-20     695   1.6%  21 on    4180   0.8%
      Titan's under 0.5     turns 1-5      87   6.9%  6-10     740   9.3%  11-20    2312  10.0%  21 on    2613   7.3%
      Titan's 0.5 to 0.8    turns 1-5   18821   0.8%  6-10   12809   3.7%  11-20   19923   4.9%  21 on   19075   3.4%
      Titan's 0.8 to 1.25   turns 1-5   40574   0.8%  6-10   41012   1.8%  11-20   59179   2.3%  21 on   53767   1.2%
      Titan's over 1.25     turns 1-5      25   0.0%  6-10     339   0.9%  11-20    2583   0.2%  21 on    8548   0.1%
      draws 4.0%, unfinished after 600 turns 0.0%
