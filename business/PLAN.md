# Company plan

Written 2026-12-24. This is a researched sketch, not legal or tax advice. Items marked (confirm) go to the
accountant before you rely on them. It assumes usbTypeF is a US citizen or tax resident living in Texas, and
that goochie is an Austrian tax resident with no US citizenship or green card.

## The recommendation

**One Texas corporation (an "Inc."), taxed as a normal C corporation. Both of you own shares, and usbTypeF is
the director and runs it from Texas.**

Why it fits:

- **Money can stay in the company.** The company pays 21% federal tax on *profit*. You two owe nothing
  personally until it pays you a dividend or salary.
- **Tokens and marketing are ordinary business costs.** $5,000 of sales minus $4,500 of tokens and ads is $500
  of profit, so about $105 of tax.
- **Texas has no corporate income tax.** It has a franchise tax, with nothing due below $2.65M revenue
  (2026 and 2027 reports). You still file a short information report each year.
- **Stores like it.** A US company fills in a W-9 and avoids the foreign-seller withholding paperwork.
- **It is a company in both countries' eyes.** An LLC can be seen differently in the US and Austria, which is
  where cross-border trouble tends to start.

## Why not the others

- **Normal Texas LLC:** the obvious choice, and the wrong one here. By default its profit is taxed on both of
  you personally each year, even if the money never leaves the company. goochie would need a US tax number
  and a US tax return, and the LLC would have to withhold US tax on goochie's share.
- **S corporation:** not allowed with a shareholder who is a nonresident foreigner.
- **Austrian GmbH or FlexCo:** workable, but heavier. EUR 10,000 capital (at least 5,000 paid in, which the company
  can spend), a EUR 500 minimum tax per year even with no profit, 23% on profit, double-entry books and public
  yearly accounts. My guess is EUR 2,000 to 4,500 a year in running costs. goochie as managing director may owe
  SVS social insurance even unpaid. (confirm) usbTypeF gets US foreign-company rules: form 5471 at least when
  buying in (yearly if US owners hold over 50%), a possible PFIC problem if income counts as passive, and no
  QSBS break. (confirm) The upside: no doubt about where it is managed if goochie runs it.
- **Delaware, Wyoming or Estonia:** Delaware and Wyoming still mean registering in Texas, so you pay twice.
  Estonia adds a third country.
- **One of you sells privately:** the cheapest way to test. But all the income is that person's, there is no
  liability shield, and splitting it can make you an accidental partnership. Only sensible as a short trial.

## The four traps

1. **Form 5472.** Any foreign owner with 25% or more means this form may have to go in with the yearly tax
   return, listing dealings between goochie and the company. The penalty starts at **$25,000**, even if no tax is
   due. Pay someone to file it.
2. **Where it is managed.** If the company is really run from Austria, Austria can tax it as Austrian. So
   usbTypeF should genuinely be the one who signs, banks and makes the day-to-day business decisions, with
   goochie as shareholder and creative. This has to be true, not just written down. Working from home in Austria
   can also create a taxable presence there. (confirm)
3. **Personal holding company tax.** An extra 20% on undistributed profit can hit closely held companies living
   off royalties, and store income may count as royalties. Active software companies are exempt if they pass
   several tests, including business costs of about 25% of income. Reinvesting in development helps. (confirm)
4. **Taking money out.** Dividends to goochie: 15% US withholding under the treaty, credited against Austria's
   27.5%. (confirm) No issue while the money stays in.

## Setup, in order

1. **One paid call each** with a US CPA who handles foreign-owned corporations and an Austrian Steuerberater.
   Questions are at the bottom.
2. **Pick a name.** Search the Texas register, the USPTO and EUIPO trademark databases, Steam, and domains.
3. **File the Texas certificate of formation** (form 201, for-profit corporation) on SOSDirect: $300. usbTypeF
   can be the registered agent for free, though the address becomes public.
4. **Get an EIN** from the IRS: free, online, with usbTypeF as responsible party. Never pay a site for this.
5. **Sign the basics:** bylaws, share issue (each pays a small cash amount for shares), an assignment of game
   rights to the company, and a shareholder agreement.
6. **Open a business bank account.** Every sale goes in, every token bill and ad comes out. No private spending.
7. **Start simple bookkeeping** from day one, and keep every invoice.

The US ownership report (BOI) you may read about is gone for US-formed companies since August 2026.

### Agree on this before any money arrives

- The split. 50/50 is fair but can deadlock, so name a tie-breaker.
- What happens if one of you quits, and who keeps which game.
- A spending limit above which both must say yes.
- That nobody is owed a salary for now.

## Stores

| Where | Cost | Their cut | Sales tax and VAT |
|---|---|---|---|
| Steam | $100 per game, credited back after $1,000 revenue | 30% | Steam handles it |
| Epic | $100 per game, recoupable | 0% on the first $1M per game per year, then 12% | Epic handles it |
| itch.io | free | you choose, 10% by default | itch handles it **only** in "Collected by itch.io" mode |
| Own website | domain | about 5% + $0.50 through Paddle or similar | they handle it as the legal seller |

- **Never use plain Stripe or PayPal on your own site.** You would become responsible for EU VAT yourselves.
- At first the website should just link to Steam and itch. Add a direct shop once people ask for it.
- Steam makes new developers wait about 30 days after paying the fee, and the store page must be public for at
  least two weeks. In practice, put the page up months ahead to collect wishlists.
- **Disclose the AI.** Steam's form covers AI-made content that players see or hear. Coding tools are exempt, but
  answer honestly about art, text, sound and music. Expect some players to dislike it.

## Before selling anything: rights check

Going by the project READMEs. "Not for sale" means as it stands today.

**Not for sale**
- `quarkane-diesel`, `leftovers/cocainediesel`: built on Cocaine Diesel (GPL code, assets under their own licenses).
- `link`: third-party Zink art packs and a Zelda font.
- `cards`: the card art came without a license.

**Fix first**
- `crabfox`: its font is marked personal use.
- Anything using Determination, Chopin Light, Park Lane, Glamorous or another downloaded font: get a commercial
  license or swap in one of our own from `fonts/`.
- `mindfuck-sp`, `re`, `rts`, `chest-nut` and others with downloaded models, sprites or fonts: find each license.
- `muskism`: a real, litigious person. Skip.

**Look cleanest** (own font, art and sound made in code)
- `breakit`, `mee-channel` (HEARTWOOD), `mercury` (LIQUIDUS), `wrap` (CURIO), `caustica`, `satisfy`, `constructor`.

Two more things:
- **The repo.** Everything here is pushed to GitHub, prebuilt exe included. If the repo is public, paid games are
  free to download. Make it private or move commercial games to a private one.
- **Weak copyright.** The US Copyright Office says prompting alone does not make you the author. Things you draw,
  write, record, select and arrange yourselves are protected better. So put real human work into each release,
  keep a record of it, and treat the name and brand as valuable.

## Current idea: test first, company later

usbTypeF pays the Claude bill, so usbTypeF sells the first games under their own name in Texas. usbTypeF agreed on
2026-12-24, is a US citizen or tax resident, and has no job contract in the way. Already there: a nearly ready
Steamworks account, a VPS for a site or small game servers, and the domains quark.casa and usbtypef.xyz.
The page to send the accountant is `CPA_CALL.md`. Move to the Texas corporation when a game brings in about $3,000 to 5,000 a year, or a buyer or publisher calls.

Working name: **GGsoft** (goochie, 2026-12-24; usbTypeF hasn't confirmed). A quick web search found no company or
trademark by that exact name. Not a proper trademark search. Branding is in `brand/`.

### "Oops" checklist (general knowledge, confirm the tax ones)

**Before the first sale**
- [ ] One US CPA call. Main question: does our setup count as a partnership? Two people building and sharing
      profit can be one without signing anything. That means its own yearly return, late penalties per partner per
      month, and US tax filings for goochie.
- [ ] Written agreement worded with that in mind: no profit sharing during the test, what happens to the rights,
      and what each gets when a company starts. A loose "we split 50/50" note could itself point to a partnership.
- [ ] Ask the CPA how to show this is a business and not a hobby. Hobby costs can't be deducted, so sales would be
      taxed without subtracting tokens. usbTypeF also owes about 15% self-employment tax on profit.
- [x] goochie: no job contract limits on side work.
- [ ] goochie is married to a US citizen. Check how the spouse files US taxes. A joint return with goochie treated
      as a US resident would make goochie's worldwide income taxable in the US and change parts of this plan.
      A green card would too.
- [ ] Repo private, or paid games moved out of it.
- [ ] License saved for every font, sound, model and picture in the game being sold.
- [ ] Name searched on Steam, USPTO and EUIPO.
- [ ] Honest AI answers on the store forms.
- [ ] itch set to "Collected by itch.io", so itch handles VAT.
- [ ] Separate bank account. Invoices saved.
- [ ] Both have a copy of the source, and a plan for store logins if one person disappears.

**Stop and ask before**
- paying goochie anything, or goochie paying for things
- signing with a publisher, buyer or investor
- hiring or paying a freelancer (get the rights in writing)
- selling directly on our own site
- using a real brand, person or someone else's characters
- either of you moving country

## Launch plan

1. **Pick one game.** My pick is BREAK IT: the pitch is obvious in a five-second clip. HEARTWOOD is second.
2. **Release a demo on itch** and watch strangers play it. Fix what confuses them.
3. **Open the Steam page** with a trailer and real screenshots, then collect wishlists.
4. **Join a Steam Next Fest** with the demo, then release at a low price.
5. **Put tools (ggcanvas, ggsculpt) on itch** as a second line, after the font check.
6. **Add Epic** once the Steam version is stable.

Don't dump 90 projects on Steam. It costs $100 each and makes the good ones look like spam.

## Rough budget

| Item | First year |
|---|---|
| Texas filing | $300 |
| Two advice calls | $300 to 800 (my estimate) |
| Yearly tax return with form 5472 | $600 to 1,500 (my estimate) |
| First Steam game | $100 |
| Domain | $15 |
| **Total before tokens and ads** | **about $1,300 to 2,700** |

This repeats at roughly $700 to 1,600 a year. **So don't file until one game is weeks from release.** If sales
don't cover the yearly accountant, close the company.

## Yearly chores

- Federal return (form 1120, plus 5472): April 15, even with no profit.
- Texas information report: May 15.
- Quarterly tax prepayments if the company expects to owe $500 or more.
- Short written minutes of yearly decisions.

### Hours per person per year (estimates, while small and paying nobody)

- **usbTypeF: about 15 to 30 hours.** Bookkeeping about an hour a month, a few hours feeding the accountant, the
  Texas report, signing things.
- **goochie: about 2 to 5 hours.** Sign the yearly decisions, confirm what you paid in or received. No US personal
  return expected while no money comes out. Austria: likely nothing to declare without a dividend. (confirm)
- It grows with salaries, dividends, contractors or a direct shop that isn't run through a legal reseller.

## If a big sale happens (50/50)

Two ways to sell. All from general knowledge, so (confirm) everything here.

- **Sell the whole company (your shares).** Taxed once, personally. goochie: 27.5% in Austria, normally no US tax.
  usbTypeF: up to about 23.8%, or possibly far less, see below.
- **Sell one game out of the company.** The company pays 21% on the gain. If the money stays in, that's all for
  now. If you pay it out, dividend tax comes on top, so about 40 to 43% in total.

Example, $2M for one game: the company keeps about $1.58M. Paid out, each half is $790k, leaving goochie about
$573k and usbTypeF about $602k. Selling the shares for $2M instead leaves goochie about $725k.

- **Startup stock break (QSBS, section 1202).** US holders of original C corporation shares can skip federal tax on
  50% of the gain after 3 years, 75% after 4 and 100% after 5, up to a large cap. Doesn't help goochie. The clock
  starts when shares are issued, which is the one good reason to file earlier.
- **Buyers check paperwork.** They want proof the company owns everything: signed rights assignments from both of
  you, a license for each font and asset, clean books. Put a clause in the shareholder agreement saying how you
  both approve a sale.

## Questions for the advisers

**US CPA**
1. Is a Texas C corporation right for us, and what do you charge for 1120 plus 5472?
2. Do we pass the software exception to the personal holding company tax?
3. How should tokens we paid for before the company existed be treated?
4. Does unpaid work done in Austria cause any US problem?

**Austrian Steuerberater**
1. Does my role make the company managed from Austria, or give it a permanent establishment here?
2. Does unpaid work as a shareholder trigger SVS social insurance or a trade license (Gewerbe)?
3. What do I declare each year if no dividend is paid?
4. Does my day job contract restrict side work or claim what I make?

## Sources

- Texas: [franchise tax](https://comptroller.texas.gov/taxes/franchise/), [filing fee law](https://texas.public.law/statutes/tex._bus._org._code_section_4.152)
- Form 5472: [IRS instructions](https://www.irs.gov/node/40646), [penalty rule](https://www.law.cornell.edu/cfr/text/26/1.6038A-4)
- Personal holding companies: [26 USC 543](https://www.law.cornell.edu/uscode/text/26/543)
- BOI: [final rule, August 2026](https://www.federalregister.gov/documents/2026/08/14/2026-16576/beneficial-ownership-information-reporting-requirement-revision)
- Austria: [company residence](https://taxsummaries.pwc.com/austria/corporate/corporate-residence), [home office rules](https://www.pwc.at/de/insights/austrian-tax-news/austrian-federal-ministry-of-finance-comments-on-the-update-of-the-oecd-commentary-on-the-model-tax-convention-regarding-home-office-permanent-establishment.html), [FlexCo](https://investinaustria.at/en/blog/flexco-a-new-legal-entity-in-austria)
- Stores: [Steam fee](https://partner.steamgames.com/doc/gettingstarted/appfee), [Steam AI form](https://www.pcgamer.com/software/ai/steam-updates-ai-disclosure-form-to-specify-that-its-focused-on-ai-generated-content-that-is-consumed-by-players-not-efficiency-tools-used-behind-the-scenes/), [Epic share](https://store.epicgames.com/distribution/revenue-programs/revenue-share), [itch payments](https://itch.io/docs/creators/payments)
- Copyright: [US Copyright Office on AI](https://blogs.loc.gov/copyright/2025/02/inside-the-copyright-offices-report-copyright-and-artificial-intelligence-part-2-copyrightability/)

From general knowledge, not looked up today: the LLC, S corporation and 5471 points, the 21% rate, the dividend
treaty rate, the exact 25% software test, Steam's 30% cut and waiting times, itch's default cut, and the filing dates.
