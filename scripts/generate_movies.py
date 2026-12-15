#!/usr/bin/env python3
"""Write a CSV shaped like the IMDB movie_metadata.csv the assignments use.

The 28 columns, their order, and their types match the assignment's listing.
The values are random, but they carry the quirks a sorter must handle:

- titles with commas, quotes, and line breaks, which need enclosures;
- a no-break space (U+00A0) after every title, as in the real data set;
- empty fields in every numeric column;
- names that differ only in case or leading whitespace.

Usage: generate_movies.py <rows> [seed] > movies.csv
"""

import random
import sys

COLUMNS = [
    "color", "director_name", "num_critic_for_reviews", "duration",
    "director_facebook_likes", "actor_3_facebook_likes", "actor_2_name",
    "actor_1_facebook_likes", "gross", "genres", "actor_1_name", "movie_title",
    "num_voted_users", "cast_total_facebook_likes", "actor_3_name",
    "facenumber_in_poster", "plot_keywords", "movie_imdb_link",
    "num_user_for_reviews", "language", "country", "content_rating", "budget",
    "title_year", "actor_2_facebook_likes", "imdb_score", "aspect_ratio",
    "movie_facebook_likes",
]

INTEGER_COLUMNS = {
    "num_critic_for_reviews", "duration", "director_facebook_likes",
    "actor_3_facebook_likes", "actor_1_facebook_likes", "gross",
    "num_voted_users", "cast_total_facebook_likes", "facenumber_in_poster",
    "num_user_for_reviews", "budget", "title_year", "actor_2_facebook_likes",
    "movie_facebook_likes",
}

NAME_COLUMNS = {"director_name", "actor_1_name", "actor_2_name", "actor_3_name"}

WORDS = ["the", "dark", "knight", "avatar", "star", "wars", "love", "war",
         "man", "of", "steel", "a", "z", "Ab", "ab", "zz", "Été", "x"]
NAMES = ["James Cameron", "Christopher Nolan", "Doug Walker", "Ab", "ab",
         " Ab", "Zz", "", ""]
GENRES = ["Action", "Adventure", "Comedy", "Drama", "Sci-Fi", "Thriller"]
OTHER = ["English", "French", "USA", "UK", "PG-13", "R", ""]


def enclose(value):
    """Enclose a field in quotes if CSV needs it to, doubling inner quotes."""
    if any(c in value for c in ',"\n') or value != value.strip(" \t"):
        return '"' + value.replace('"', '""') + '"'
    return value


def number(column, rng):
    """A numeric field, empty 8% of the time."""
    if rng.random() < 0.08:
        return ""
    if column in INTEGER_COLUMNS:
        return str(rng.randint(-5, 300000))
    if column == "imdb_score":
        return f"{rng.uniform(1, 10):.1f}"
    return str(rng.choice([1.33, 1.78, 1.85, 2.35, 16]))


def title(rng):
    """A movie title, sometimes with a comma, quotes, or a line break."""
    text = " ".join(rng.choice(WORDS) for _ in range(rng.randint(1, 4)))
    roll = rng.random()
    if roll < 0.10:
        text += ", part " + str(rng.randint(1, 3))
    elif roll < 0.15:
        text = 'the "' + text + '"'
    elif roll < 0.18:
        text += "\nsecond line"
    return text + " "


def field(column, index, rng):
    """One field of one record."""
    if column in INTEGER_COLUMNS or column in ("imdb_score", "aspect_ratio"):
        return number(column, rng)
    if column == "movie_title":
        return title(rng)
    if column in NAME_COLUMNS:
        return rng.choice(NAMES)
    if column == "color":
        return rng.choice(["Color", " Black and White", ""])
    if column == "genres":
        return "|".join(rng.sample(GENRES, rng.randint(1, 3)))
    if column == "plot_keywords":
        return "|".join(rng.sample(WORDS, 3))
    if column == "movie_imdb_link":
        return f"http://www.imdb.com/title/tt{index:07d}/?ref_=fn_tt_tt_1"
    return rng.choice(OTHER)


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__.strip().splitlines()[-1])

    rows = int(sys.argv[1])
    rng = random.Random(int(sys.argv[2]) if len(sys.argv) == 3 else 214)

    out = sys.stdout
    out.write(",".join(COLUMNS) + "\n")
    for index in range(rows):
        out.write(",".join(enclose(field(c, index, rng)) for c in COLUMNS) + "\n")


if __name__ == "__main__":
    main()
