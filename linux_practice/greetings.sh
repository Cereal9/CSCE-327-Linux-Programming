#!/bin/bash

# This is our first script.

echo 'What is your name? then press Enter'

read name

random_num=$(($RANDOM % 10))

if [ $random_num -eq 0 ]; then
    echo "Wassup $name"
elif [ $random_num -eq 1 ]; then
    echo "Hello $name"
elif [ $random_num -eq 2 ]; then
    echo "Hi $name"
elif [ $random_num -eq 3 ]; then
    echo "Good morning $name"
elif [ $random_num -eq 4 ]; then
    echo "Good afternoon $name"
elif [ $random_num -eq 5 ]; then
    echo "Good evening $name"
elif [ $random_num -eq 6 ]; then
    echo "Clown"
elif [ $random_num -eq 7 ]; then
    echo "How is it going $name"
elif [ $random_num -eq 8 ]; then
    echo "Shut up, $name"
elif [ $random_num -eq 9 ]; then
    echo "Where is my drink, $name?"
fi
