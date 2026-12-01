set throttle off
set output [file normalize [file join [file dirname [info script]] .. out game-test]]
set case $::env(ALCATRAZ_GAME_CASE)
set file [open [file join $output .. alcatraz.noi] r]
set symbols [read $file]
close $file
if {![regexp {DEF _g_Font_MGL_Sample6 (0x[0-9A-Fa-f]+)} $symbols -> address]} {
	error "fonte nao encontrada"
}
set file [open [file join $output .. alcatraz.com] rb]
fconfigure $file -translation binary
seek $file [expr {$address - 0x100}]
set font [read $file 2052]
close $file

proc pixel {image x y} {
	binary scan $image @[expr {$y * 128 + $x / 2}]c pair
	expr {$x % 2 ? ($pair & 15) : (($pair >> 4) & 15)}
}

proc text_matches {image x y text {white 9}} {
	binary scan $::font @2cu first
	foreach character [split $text ""] {
		scan $character %c code
		if {$code == 32} {
			incr x 6
			continue
		}
		for {set row 0} {$row < 8} {incr row} {
			binary scan $::font @[expr {4 + ($code - $first) * 8 + $row}]c bits
			for {set col 0} {$col < 6} {incr col} {
				if {($bits & (0x80 >> $col)) &&
					[pixel $image [expr {$x + $col}] [expr {$y + $row}]] != $white} {return 0}
			}
		}
		incr x 6
	}
	return 1
}

proc fail {message} {
	screenshot -raw [file join $::output "$::case-failure.png"]
	set file [open [file join $::output "$::case.log"] w]
	puts $file "FAIL $message"
	close $file
	exit
	return -code error $message
}

proc save_screen {name image} {
	foreach {suffix data} [list vram $image palette [debug read_block {VDP palette} 0 32]] {
		set file [open [file join $::output "$name.$suffix"] wb]
		fconfigure $file -translation binary
		puts -nonewline $file $data
		close $file
	}
}

proc press {row mask} {
	keymatrixdown $row $mask
	set duration [expr {[info exists ::env(ALCATRAZ_RESTART_TEST)] ||
		[info exists ::env(ALCATRAZ_REBOOT_TEST)] ||
		[info exists ::env(ALCATRAZ_ROOM_TEST)] ||
		[info exists ::env(ALCATRAZ_EFFECTS_TEST)] ? 0.55 : 0.16}]
	if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)]} {set duration 1.2}
	after time $duration [list keymatrixup $row $mask]
}

proc send_next {} {
	if {![llength $::keys]} {
		if {[info exists ::audio_callback]} {
			after time 0.2 $::audio_callback
			unset ::audio_callback
			return
		}
		set delay [expr {[info exists ::env(ALCATRAZ_EFFECTS_TEST)] ? 1.0 : 0.5}]
		after time $delay verify_step
		return
	}
	set key [lindex $::keys 0]
	set ::keys [lrange $::keys 1 end]
	if {$key eq "ENTER"} {
		press 7 0x80
		if {[info exists ::audio_callback]} {
			after time 0.05 $::audio_callback
			unset ::audio_callback
			return
		}
	} elseif {$key eq "BACK"} {
		press 7 0x20
	} elseif {$key eq "LEFT"} {
		press 8 0x10
	} elseif {$key eq "RIGHT"} {
		press 8 0x80
	} elseif {$key eq " "} {
		press 8 0x01
	} else {
		set index [string first $key ABCDEFGHIJKLMNOPQRSTUVWXYZ]
		if {$index < 0} {fail "tecla inesperada $key"}
		if {$index < 2} {
			set row 2
			set bit [expr {$index + 6}]
		} else {
			set row [expr {3 + ($index - 2) / 8}]
			set bit [expr {($index - 2) % 8}]
		}
		press $row [expr {1 << $bit}]
	}
	set delay [expr {[info exists ::env(ALCATRAZ_RESTART_TEST)] ||
		[info exists ::env(ALCATRAZ_REBOOT_TEST)] ||
		[info exists ::env(ALCATRAZ_ROOM_TEST)] ||
		[info exists ::env(ALCATRAZ_EFFECTS_TEST)] ? 0.85 : 0.34}]
	if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)]} {set delay 2.0}
	after time $delay send_next
}

proc next_step {} {
	if {$::step >= [llength $::steps]} {
		if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)] && !$::effects_music_checked} {
			set ::effects_music_probes 0
			probe_effects_music finish
			return
		}
		press 7 0x04
		after time 4 {
			if {([debug read {VDP regs} 0] & 14) == 6} {fail "Esc nao retornou ao DOS"}
			screenshot -raw [file join $::output "$::case-exit.png"]
			set file [open [file join $::output "$::case.log"] w]
			puts $file PASS
			close $file
			exit
		}
		return
	}
	lassign [lindex $::steps $::step] command expected inventory expected_room expected_exits expected_motor
	set ::expected $expected
	set ::inventory $inventory
	set ::command $command
	set ::expected_room $expected_room
	set ::expected_exits $expected_exits
	set ::expected_motor $expected_motor
	set ::input_wait_count 0
	if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)]} {set ::played_effects {}}
	set ::motor_wait_count 0
	incr ::step
	if {$command eq "<LEFT>"} {
		set ::keys {LEFT}
	} elseif {$command eq "<RIGHT>"} {
		set ::keys {RIGHT}
	} elseif {$command eq "<FULL>"} {
		set ::keys [split [string repeat A 31] ""]
	} elseif {$command eq "<ENTER>"} {
		set ::keys {ENTER}
	} elseif {$command eq "<BACKSPACE>"} {
		if {$::case eq "pt"} {
			set ::keys {P E G U X BACK E { } C A M A ENTER}
		} else {
			set ::keys {T A K X BACK E { } B E D ENTER}
		}
	} else {
		set ::keys [split $command ""]
		lappend ::keys ENTER
	}
	send_next
}

proc audio_command {command callback} {
	set ::audio_callback $callback
	set ::keys [split $command ""]
	lappend ::keys ENTER
	send_next
}

proc probe_music {} {
	if {[debug read {PSG regs} 8] > 0 &&
		([debug read {MSX Music regs} 0x20] & 0x10)} {
		set ::music_seen 1
	}
	if {[debug read {PSG regs} 0] == 87} {
		set ::stream_refill_seen 1
	}
	if {[incr ::music_probes] < 140} {
		after time 0.02 probe_music
		return
	}
	if {!$::music_seen || !$::stream_refill_seen} {
		fail "PSG/FM music or streamed buffer refill was not observed"
	}
	audio_command "O" probe_effect
}

proc probe_effect {} {
	set volume [debug read {PSG regs} 10]
	set mixer [debug read {PSG regs} 7]
	set fm [debug read {MSX Music regs} 0x28]
	if {$volume > 0 && ($mixer & 4) == 0 && ($fm & 0x10) != 0} {
		set ::effect_seen 1
	}
	if {[incr ::effect_probes] < 140} {
		after time 0.02 probe_effect
		return
	}
	if {!$::effect_seen} {fail "PSG/FM sound effect was not observed"}
	audio_command "DEBUG STOP" finish_audio_test
}

proc finish_audio_test {} {
	set file [open [file join $::output "$::case.log"] w]
	puts $file PASS
	close $file
	exit
}

proc start_audio_test {} {
	set ::music_seen 0
	set ::stream_refill_seen 0
	set ::music_probes 0
	set ::effect_seen 0
	set ::effect_probes 0
	audio_command "DEBUG MUSIC" probe_music
}

proc probe_effects_music {stage} {
	if {[debug read {PSG regs} 8] > 0 &&
		([debug read {MSX Music regs} 0x20] & 0x10)} {
		if {$stage eq "finish"} {set ::effects_music_checked 1}
		next_step
		return
	}
	if {[incr ::effects_music_probes] >= 200} {
		fail "musica PSG/FM nao tocou durante o teste de efeitos"
	}
	after time 0.1 [list probe_effects_music $stage]
}

proc start_restart_test {} {
	set command [expr {$::case eq "pt" ? "PEGUE LENCOL" : "TAKE SHEET"}]
	audio_command $command {after time 2 restart_after_take}
}

proc room_check {name number visible} {
	set image [debug read_block VRAM 0 27136]
	if {![text_matches $image 86 2 $name]} {fail "nome de sala esperado: $name"}
	set shown [text_matches $image 220 2 $number 10]
	if {$shown != $visible} {fail "numero $number visivel: $shown, esperado: $visible"}
}

proc start_room_test {} {
	set name [expr {$::case eq "pt" ? "CELA" : "CELL"}]
	room_check $name R079 0
	audio_command "DEBUG ROOM" {after time 2 room_test_enabled}
}

proc room_test_enabled {} {
	set name [expr {$::case eq "pt" ? "CELA" : "CELL"}]
	room_check $name R079 1
	set direction [expr {$::case eq "pt" ? "O" : "W"}]
	audio_command $direction {after time 2 room_test_moved}
}

proc room_test_moved {} {
	set name [expr {$::case eq "pt" ? "GRADES" : "BARS"}]
	room_check $name R078 1
	audio_command "DEBUG ROOM" {after time 2 room_test_disabled}
}

proc room_test_disabled {} {
	set name [expr {$::case eq "pt" ? "GRADES" : "BARS"}]
	room_check $name R078 0
	set direction [expr {$::case eq "pt" ? "L" : "E"}]
	audio_command $direction {after time 2 room_test_returned}
}

proc room_test_returned {} {
	set name [expr {$::case eq "pt" ? "CELA" : "CELL"}]
	room_check $name R079 0
	audio_command "DEBUG ROOM" {after time 2 room_test_restart}
}

proc room_test_restart {} {
	set name [expr {$::case eq "pt" ? "CELA" : "CELL"}]
	room_check $name R079 1
	set command [expr {$::case eq "pt" ? "REINICIAR" : "RESTART"}]
	audio_command $command {after time 2 room_test_reset}
}

proc room_test_reset {} {
	set name [expr {$::case eq "pt" ? "CELA" : "CELL"}]
	room_check $name R079 0
	set file [open [file join $::output "$::case.log"] w]
	puts $file PASS
	close $file
	exit
}

proc restart_after_take {} {
	set image [debug read_block VRAM 0 27136]
	set item [expr {$::case eq "pt" ? "LENCOL" : "SHEET"}]
	if {![text_matches $image 182 34 $item]} {fail "restart setup: sheet not carried"}
	set command [expr {$::case eq "pt" ? "O" : "W"}]
	audio_command $command {after time 2 restart_after_move}
}

proc restart_after_move {} {
	set image [debug read_block VRAM 0 27136]
	set room [expr {$::case eq "pt" ? "ALCATRAZ  /  GRADES" : "ALCATRAZ  /  BARS"}]
	if {![text_matches $image 8 2 $room]} {fail "restart setup: movement failed"}
	audio_command "DEBUG ROOM" {after time 2 restart_after_room_debug}
}

proc restart_after_room_debug {} {
	set image [debug read_block VRAM 0 27136]
	if {![text_matches $image 220 2 "R078" 10]} {fail "restart setup: room number not enabled"}
	audio_command "DEBUG MAPA" {after time 2 restart_after_cheat}
}

proc restart_after_cheat {} {
	set image [debug read_block VRAM 0 27136]
	set title [expr {$::case eq "pt" ? "ALCATRAZ  /  MAPA COMPLETO" : "ALCATRAZ  /  FULL MAP"}]
	if {![text_matches $image 8 2 $title]} {fail "restart setup: full map not enabled"}
	if {([debug read {VDP regs} 1] & 0x40) == 0} {
		after time 0.5 restart_after_cheat
		return
	}
	press 8 0x01
	set ::restart_room_attempts 0
	after time 1 restart_wait_for_room
}

proc restart_wait_for_room {} {
	set image [debug read_block VRAM 0 27136]
	set title [expr {$::case eq "pt" ? "ALCATRAZ  /  GRADES" : "ALCATRAZ  /  BARS"}]
	set exits [expr {$::case eq "pt" ? "SAIDAS: L" : "EXITS: E"}]
	if {([debug read {VDP regs} 1] & 0x40) == 0 ||
		![text_matches $image 8 2 $title] || ![text_matches $image 8 163 $exits 10] ||
		![text_matches $image 8 193 ">" 10]} {
		if {[incr ::restart_room_attempts] >= 100} {
			fail "restart setup: room redraw did not finish"
		}
		after time 0.5 restart_wait_for_room
		return
	}
	set ::restart_music_attempts 0
	after time 2 {audio_command "DEBUG MUSIC" {after time 0.2 restart_after_music}}
}

proc restart_after_music {} {
	if {[debug read {PSG regs} 8] == 0} {
		if {[incr ::restart_music_attempts] >= 200} {
			fail "restart setup: debug music not playing"
		}
		after time 0.2 restart_after_music
		return
	}
	if {[info exists ::env(ALCATRAZ_REBOOT_TEST)]} {
		set ::reboot_attempts 0
		audio_command "REBOOT" {after time 2 reboot_check_language}
		return
	}
	set command [expr {$::case eq "pt" ? "REINICIAR" : "RESTART"}]
	audio_command $command {after time 2 restart_check_cell}
}

proc restart_check_cell {} {
	set image [debug read_block VRAM 0 27136]
	set title [expr {$::case eq "pt" ? "ALCATRAZ  /  CELA" : "ALCATRAZ  /  CELL"}]
	set room [expr {$::case eq "pt" ? "VOCE ESTA EM SUA CELA." : "YOU ARE IN YOUR CELL."}]
	set sheet [expr {$::case eq "pt" ? ", LENCOL" : ", SHEET"}]
	set sheet_x [expr {$::case eq "pt" ? 68 : 62}]
	set empty [expr {$::case eq "pt" ? "VAZIO" : "EMPTY"}]
	if {![text_matches $image 8 2 $title] || ![text_matches $image 8 119 $room] ||
		![text_matches $image $sheet_x 130 $sheet] || ![text_matches $image 166 40 $empty] ||
		[pixel $image 65 65] != 12 || [text_matches $image 220 2 "R079" 10]} {
		fail "restart did not restore the initial cell and inventory"
	}
	if {[debug read {PSG regs} 8] != 0 || ([debug read {MSX Music regs} 0x20] & 0x10)} {
		fail "restart did not stop debug music"
	}
	set command [expr {$::case eq "pt" ? "MAPA" : "MAP"}]
	audio_command $command {after time 2 restart_check_map}
}

proc restart_check_map {} {
	set image [debug read_block VRAM 0 27136]
	set title [expr {$::case eq "pt" ? "ALCATRAZ  /  MAPA" : "ALCATRAZ  /  MAP"}]
	set full [expr {$::case eq "pt" ? "ALCATRAZ  /  MAPA COMPLETO" : "ALCATRAZ  /  FULL MAP"}]
	if {![text_matches $image 8 2 $title] || [text_matches $image 8 2 $full] ||
		[pixel $image 134 108] != 1} {
		fail "restart did not clear the full map or visited rooms"
	}
	press 8 0x01
	after time 2 {
		set file [open [file join $::output "$::case.log"] w]
		puts $file PASS
		close $file
		exit
	}
}

proc reboot_check_language {} {
	set image [debug read_block VRAM 0 27136]
	if {![text_matches $image 76 30 "IDIOMA / LANGUAGE" 3] ||
		[pixel $image 17 61] != 6 || [pixel $image 139 61] != 8} {
		if {[incr ::reboot_attempts] < 40} {
			after time 0.5 reboot_check_language
			return
		}
		fail "reboot did not return to language selection"
	}
	if {[debug read {PSG regs} 8] != 0 || ([debug read {MSX Music regs} 0x20] & 0x10)} {
		fail "reboot did not stop debug music"
	}
	if {[info exists ::reboot_exit]} {
		press 7 0x04
		after time 4 {
			if {([debug read {VDP regs} 0] & 14) == 6} {
				fail "Esc after reboot did not return to DOS"
			}
			set file [open [file join $::output "$::case.log"] w]
			puts $file PASS
			close $file
			exit
		}
		return
	}
	after time 1 reboot_choose_language
}

proc reboot_choose_language {} {
	set image [debug read_block VRAM 0 27136]
	if {![text_matches $image 76 30 "IDIOMA / LANGUAGE" 3]} {
		fail "held Enter advanced language selection"
	}
	set ::reboot_language [expr {$::case eq "pt" ? "en" : "pt"}]
	if {$::reboot_language eq "en"} {
		press 8 0x80
		after time 2 reboot_confirm_language
	} else {
		reboot_confirm_language
	}
}

proc reboot_confirm_language {} {
	set image [debug read_block VRAM 0 27136]
	set expected [expr {$::reboot_language eq "en" ? 6 : 8}]
	if {[pixel $image 139 61] != $expected} {fail "reboot language choice failed"}
	press 7 0x80
	set ::reboot_attempts 0
	after time 2 reboot_check_diagnostic
}

proc reboot_check_diagnostic {} {
	set image [debug read_block VRAM 0 27136]
	set title [expr {$::reboot_language eq "en" ? "SYSTEM CHECK" : "VERIFICACAO DO SISTEMA"}]
	if {![text_matches $image 32 52 $title 4]} {
		if {[incr ::reboot_attempts] < 40} {
			after time 0.5 reboot_check_diagnostic
			return
		}
		fail "reboot did not run diagnostics in the selected language"
	}
	press 7 0x80
	set ::reboot_attempts 0
	set ::reboot_psg_seen 0
	set ::reboot_fm_seen 0
	after time 2 reboot_wait_title
}

proc reboot_wait_title {} {
	if {[debug read {PSG regs} 8] > 0} {set ::reboot_psg_seen 1}
	foreach reg {0x20 0x21 0x22 0x23 0x24} {
		if {[debug read {MSX Music regs} $reg] & 0x10} {set ::reboot_fm_seen 1}
	}
	if {$::reboot_psg_seen && $::reboot_fm_seen} {
		press 8 0x01
		after time 14 reboot_check_cell
		return
	}
	if {[incr ::reboot_attempts] >= 800} {fail "opening music did not restart"}
	after time 0.05 reboot_wait_title
}

proc reboot_check_cell {} {
	set image [debug read_block VRAM 0 27136]
	set en [expr {$::reboot_language eq "en"}]
	set title [expr {$en ? "ALCATRAZ  /  CELL" : "ALCATRAZ  /  CELA"}]
	set room [expr {$en ? "YOU ARE IN YOUR CELL." : "VOCE ESTA EM SUA CELA."}]
	set sheet [expr {$en ? ", SHEET" : ", LENCOL"}]
	set sheet_x [expr {$en ? 62 : 68}]
	set empty [expr {$en ? "EMPTY" : "VAZIO"}]
	if {![text_matches $image 8 2 $title] || ![text_matches $image 8 119 $room] ||
		![text_matches $image $sheet_x 130 $sheet] || ![text_matches $image 166 40 $empty] ||
		[pixel $image 65 65] != 12 || [text_matches $image 220 2 "R079" 10]} {
		fail "reboot did not start a clean game in the selected language"
	}
	set command [expr {$en ? "MAP" : "MAPA"}]
	audio_command $command {after time 2 reboot_check_map}
}

proc reboot_check_map {} {
	set image [debug read_block VRAM 0 27136]
	set en [expr {$::reboot_language eq "en"}]
	set title [expr {$en ? "ALCATRAZ  /  MAP" : "ALCATRAZ  /  MAPA"}]
	set full [expr {$en ? "ALCATRAZ  /  FULL MAP" : "ALCATRAZ  /  MAPA COMPLETO"}]
	if {![text_matches $image 8 2 $title] || [text_matches $image 8 2 $full] ||
		[pixel $image 134 108] != 1} {
		fail "reboot did not clear the full map or visited rooms"
	}
	press 8 0x01
	after time 2 {
		set ::reboot_exit 1
		set ::reboot_attempts 0
		audio_command "REBOOT" {after time 2 reboot_check_language}
	}
}

proc probe_opening_audio {} {
	if {[debug read {PSG regs} 8] > 0} {
		set ::opening_psg_seen 1
	}
	foreach reg {0x20 0x21 0x22 0x23 0x24} {
		if {[debug read {MSX Music regs} $reg] & 0x10} {
			set ::opening_fm_seen 1
		}
	}
	if {$::opening_psg_seen && $::opening_fm_seen} {
		if {[info exists ::env(ALCATRAZ_AUDIO_TEST)]} {
			if {![regexp {DEF _Audio_Update (0x[0-9A-Fa-f]+)} $::symbols -> address]} {
				fail "Audio_Update not found"
			}
			set ::opening_last_update -1
			set ::opening_update_count 0
			set ::opening_loop_seen 0
			set ::opening_bp [debug set_bp $address {} {check_opening_cadence}]
			set ::opening_wp [debug set_watchpoint write_io 0xa0 {} {
				if {$::wp_last_value == 7} {set ::opening_loop_seen 1}
			}]
			after time 23 finish_opening_probe
		} else {
			after time 1 finish_opening_probe
		}
		return
	}
	if {[incr ::opening_audio_probes] >= 1500} {fail "opening music did not start"}
	after time 0.02 probe_opening_audio
}

proc check_opening_cadence {} {
	set now [machine_info time]
	if {$::opening_last_update >= 0 && $now - $::opening_last_update > 0.04} {
		fail "opening music update stalled for [expr {$now - $::opening_last_update}] seconds"
	}
	set ::opening_last_update $now
	incr ::opening_update_count
}

proc finish_opening_probe {} {
	if {[info exists ::opening_bp]} {
		debug remove_bp $::opening_bp
		debug remove_watchpoint $::opening_wp
		if {$::opening_update_count < 1000 || !$::opening_loop_seen} {
			fail "opening music did not complete a loop"
		}
	}
	press 8 0x01
	after time 14 start_game
}

proc verify_step {} {
	set image [debug read_block VRAM 0 27136]
	if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)]} {
		set pending 0
		for {set y 193} {$y < 201 && !$pending} {incr y} {
			for {set x 20} {$x < 205} {incr x} {
				if {[pixel $image $x $y] != 0} {set pending 1; break}
			}
		}
		if {$pending} {
			if {[incr ::input_wait_count] >= 200} {fail "comando nao terminou: $::command"}
			after time 0.1 verify_step
			return
		}
	}
	set expected $::expected
	if {$expected eq "VOCE ESTA NA SALA"} {set expected "VOCE ESTA EM:"}
	if {$expected eq "YOU ARE IN ROOM"} {set expected "YOU ARE IN:"}
	if {![text_matches $image 8 119 $expected]} {
		save_screen "failed-$::step" $image
		fail "comando $::command: resposta esperada $::expected"
	}
	if {$::expected_room ne "" &&
		![text_matches $image 220 2 $::expected_room 10]} {
		fail "comando $::command: sala esperada $::expected_room"
	}
	if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)]} {
		set expected_fx -1
		if {[dict exists $::effect_commands $::command]} {
			set expected_fx [dict get $::effect_commands $::command]
		}
		if {$::expected in {"AS GRADES IMPEDEM A PASSAGEM." "THE BARS BLOCK YOUR WAY."
			"O PRESIDIARIO JA AJUDOU VOCE." "THE INMATE ALREADY HELPED YOU."}} {
			set expected_fx -1
		}
		if {($expected_fx < 0 && [llength $::played_effects] != 0) ||
			($expected_fx >= 0 && $::played_effects ne [list $expected_fx])} {
			save_screen "fx-fail" $image
			fail "comando $::command: resposta $::expected, efeito $::played_effects, esperado $expected_fx, PC=[format %04X [reg PC]]"
		}
		if {$::expected_room in {R049 R050 R051 R052 R063 R066 R077 R078}} {
			scan [string range $::expected_room 1 end] %d number
			set level [expr {$number % 3}]
			set wall [lindex {5 4 3} $level]
			set floor [lindex {7 6 15} $level]
			if {[pixel $image 6 29] != $wall || [pixel $image 10 85] != $floor} {
				fail "iluminacao inesperada em $::expected_room"
			}
			if {$number == 50 && [pixel $image 15 39] != 12} {
				fail "painel de recados ausente"
			}
			if {$number == 51 && [pixel $image 20 32] != 1} {
				fail "rachadura ausente"
			}
		}
		switch -- $::expected_room {
			R049 {set name [expr {$::case eq "pt" ? "ALA CENTRAL" : "CENTRAL WING"}]}
			R024 {set name [expr {$::case eq "pt" ? "OFICINA" : "WORKSHOP"}]}
			R035 {set name [expr {$::case eq "pt" ? "PORTA DA SERRA" : "SAW DOOR"}]}
			default {set name ""}
		}
		if {$name ne "" && ![text_matches $image 86 2 $name]} {
			fail "comando $::command: nome esperado $name"
		}
		if {$::expected_room eq "R049" &&
			![text_matches $image 92 119 $name 10]} {
			fail "nome de sala ausente da descricao"
		}
	}
	if {$::expected_exits ne "" &&
		![text_matches $image 8 163 $::expected_exits 10]} {
		fail "comando $::command: saidas esperadas $::expected_exits"
	}
	if {$::expected_motor ne ""} {
		set motor_on [expr {[debug read {PSG regs} 10] > 0 &&
			([debug read {MSX Music regs} 0x28] & 0x10) != 0}]
		if {$motor_on != ($::expected_motor eq "ON")} {
			if {[incr ::motor_wait_count] < 100} {
				after time 0.1 verify_step
				return
			}
			fail "comando $::command: motor esperado $::expected_motor"
		}
	}
	if {$::inventory eq "EMPTY"} {
		set label [expr {$::case eq "pt" ? "VAZIO" : "EMPTY"}]
		if {![text_matches $image 166 40 $label]} {fail "inventario deveria estar vazio"}
	} elseif {$::inventory ne "-"} {
		set y 34
		foreach item [split $::inventory "+"] {
			if {![text_matches $image 182 $y $item]} {fail "inventario: esperado $item em $y"}
			incr y 10
		}
	}
	if {$::inventory ne "-" && $::command eq "OLHE" && $::expected eq "VOCE ESTA EM SUA CELA." &&
		![text_matches $image 68 130 ", CORDA"]} {
		fail "corda deixada na cela nao aparece na descricao"
	}
	if {$::inventory ne "-" && $::command eq "LOOK" && $::expected eq "YOU ARE IN YOUR CELL." &&
		![text_matches $image 62 130 ", ROPE"]} {
		fail "rope deixada na cela nao aparece na descricao"
	}
	if {$::command eq "OLHE" && $::expected eq "VOCE ESTA NO CORREDOR." &&
		![text_matches $image 8 130 "AQUI: COMIDA"]} {
		fail "comida deixada no corredor nao aparece na descricao"
	}
	if {$::command eq "LOOK" && $::expected eq "YOU ARE IN THE CORRIDOR." &&
		![text_matches $image 8 130 "HERE: FOOD"]} {
		fail "food deixada no corredor nao aparece na descricao"
	}
	if {$::command in {"PEGUE LENCOL" "TAKE SHEET"} && [pixel $image 65 65] == 12} {
		fail "lencol carregado ou consumido ainda aparece na cama"
	}
	if {$::command in {"SOLTE LENCOL" "LEAVE SHEET"} && [pixel $image 65 65] != 12} {
		fail "lencol deixado nao aparece na cena"
	}
	if {$::command in {"PECA COMIDA GUARDA" "ASK FOOD OFFICER"} &&
		[pixel $image 110 42] == 10} {
		fail "guarda continua na cena depois de sair"
	}
	if {$::command in {"ABRA GRADES CHAVE" "OPEN BARS KEYS"} &&
		$::expected in {"AS GRADES ABRIRAM!" "THE BARS ARE OPEN!"} &&
		[pixel $image 16 40] == 8} {
		fail "as grades continuam fechadas na cena"
	}
	if {$::expected_room eq "R066" &&
		$::command in {"O" "W"} &&
		$::expected in {"AS GRADES IMPEDEM A PASSAGEM." "THE BARS BLOCK YOUR WAY."} &&
		[pixel $image 16 40] != 8} {
		fail "grades de R066 deveriam continuar fechadas"
	}
	if {$::command in {"SOLTE COMIDA" "LEAVE FOOD"} && [pixel $image 48 90] != 11} {
		fail "comida deixada nao aparece na cena"
	}
	if {$::case eq "pt" && !$::guard_saved && $::expected eq "VOCE ESTA JUNTO AS GRADES."} {
		if {[pixel $image 110 42] != 10 || [pixel $image 16 40] != 8} {
			fail "guarda ou grades fechadas ausentes na cena"
		}
		set ::guard_saved 1
		save_screen guard $image
	}
	if {$::case eq "pt" && !$::corridor_saved && $::expected eq "VOCE ESTA NO CORREDOR."} {
		set ::corridor_saved 1
		save_screen corridor $image
	}
	if {$::command in {"OLHE" "LOOK"} && $::expected_room eq "R064"} {
		set expected_here [expr {$::case eq "pt" ? "AQUI: PRESIDIARIO" : "HERE: PRISONER"}]
		if {$::inventory in {"CORDA+COMIDA" "ROPE+FOOD"}} {
			append expected_here [expr {$::case eq "pt" ? ", COBERTOR" : ", BLANKET"}]
		}
		if {![text_matches $image 8 130 $expected_here]} {
			fail "inmate or blanket missing from the room description"
		}
	}
	next_step
}

proc start_game {} {
	set image [debug read_block VRAM 0 27136]
	set title [expr {$::case eq "pt" ? "ALCATRAZ  /  CELA" : "ALCATRAZ  /  CELL"}]
	set room [expr {$::case eq "pt" ? "VOCE ESTA EM SUA CELA." : "YOU ARE IN YOUR CELL."}]
	set sheet [expr {$::case eq "pt" ? ", LENCOL" : ", SHEET"}]
	set empty [expr {$::case eq "pt" ? "VAZIO" : "EMPTY"}]
	set sheet_x [expr {$::case eq "pt" ? 68 : 62}]
	if {![info exists ::env(ALCATRAZ_EXIT_TEST)] &&
		(![text_matches $image 8 2 $title] || ![text_matches $image 8 119 $room] ||
		![text_matches $image $sheet_x 130 $sheet] || ![text_matches $image 166 40 $empty] ||
		[pixel $image 6 18] != 2 || [pixel $image 6 100] != 6 ||
		[pixel $image 65 65] != 12)} {
		fail "tela inicial da cela, objetos ou paleta"
	}
	if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)] &&
		![text_matches $image 8 163 [expr {$::case eq "pt" ? "SAIDAS: O" : "EXITS: W"}] 10]} {
		fail "saidas iniciais da cela"
	}
	if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)]} {
		if {![regexp {DEF s__HEAP (0x[0-9A-Fa-f]+)} $::symbols -> heap] ||
			![regexp {DEF _Audio_PlayEffect (0x[0-9A-Fa-f]+)} $::symbols -> effect]} {
			fail "simbolos de memoria ou efeitos nao encontrados"
		}
		set ::stack_guard [debug set_watchpoint write_mem \
			[list [expr {$heap + 32}] [expr {$heap + 159}]] {} {
				fail "escrita na margem de seguranca: endereco=[format %04X $::wp_last_address] SP=[format %04X [reg SP]] PC=[format %04X [reg PC]]"
			}]
		set ::effect_bp [debug set_bp $effect {} {lappend ::played_effects [reg A]}]
	}
	set throttle on
	after time 0.3 {
		screenshot -raw [file join $::output "$::case.png"]
		set throttle off
		if {[info exists ::env(ALCATRAZ_EXIT_TEST)]} {
			press 7 0x04
			after time 4 {
				set file [open [file join $::output "$::case-exit.regs"] w]
				puts $file [debug read {VDP regs} 0]
				close $file
				set file [open [file join $::output "$::case-exit.vram"] wb]
				fconfigure $file -translation binary
				puts -nonewline $file [debug read_block VRAM 6144 960]
				close $file
				screenshot -raw [file join $::output "$::case-exit.png"]
				set file [open [file join $::output "$::case.log"] w]
				puts $file PASS
				close $file
				exit
			}
			return
		}
		if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)]} {
			if {[catch {set ::steps [effects_steps $::steps]} error]} {
				fail $error
			}
		}
		set ::step 0
		set ::guard_saved 0
		set ::corridor_saved 0
		set ::expected_room ""
		if {[info exists ::env(ALCATRAZ_AUDIO_TEST)]} {
			if {!$::opening_psg_seen || !$::opening_fm_seen} {
				fail "opening music was not observed on PSG and FM"
			}
			start_audio_test
			return
		}
		if {[info exists ::env(ALCATRAZ_EFFECTS_TEST)]} {
			set ::effects_music_checked 0
			set ::effects_music_probes 0
			audio_command "DEBUG ROOM" {after time 2 {
				audio_command "DEBUG MUSIC" {probe_effects_music start}
			}}
			return
		}
		if {[info exists ::env(ALCATRAZ_ROOM_TEST)]} {
			start_room_test
			return
		}
		if {[info exists ::env(ALCATRAZ_RESTART_TEST)] ||
			[info exists ::env(ALCATRAZ_REBOOT_TEST)]} {
			start_restart_test
			return
		}
		audio_command "DEBUG ROOM" {after time 2 next_step}
	}
}

proc effect_step {steps command room response exits motor {display_room ""}} {
	foreach step $steps {
		if {[lindex $step 0] ne $command ||
			($room ne "" && [lindex $step 3] ne $room) ||
			($response ne "" && [lindex $step 1] ne $response)} {
			continue
		}
		if {$display_room eq ""} {set display_room $room}
		return [list $command [lindex $step 1] - $display_room $exits $motor]
	}
	error "passo de efeitos nao encontrado: $command $room $response"
}

proc effects_steps {steps} {
	if {$::case eq "pt"} {
		set tear "RASGUE LENCOL"; set tie "AMARRE TIRAS"
		set west O; set east L
		set ask "PECA COMIDA GUARDA"; set throw "JOGUE CORDA"
		set take_food "PEGUE COMIDA"
		set pull "PUXE CORDA"; set open "ABRA GRADES CHAVE"
		set take "PEGUE SERRA"; set leave "SOLTE SERRA"
		set connect "COLOQUE SERRA TOMADA"; set power "LIGUE SERRA"
		set cut "CORTE PORTA SERRA"
		set corridor "VOCE ESTA NO CORREDOR."
		set thrown "A CORDA TOCOU EM ALGO."
		set pulled "A CHAVE VEIO COM A CORDA!"
		set opened "AS GRADES ABRIRAM!"
		set not_connected "COLOQUE A SERRA NA TOMADA."
		set connected "A SERRA ESTA NA TOMADA."
		set powered "A SERRA ESTA LIGADA."
		set cut_done "A PORTA CAIU EM PEDACOS."
		set label "SAIDAS:"
		set look OLHE
		set talk "FALE COM PRESIDIARIO"; set trade "DE COMIDA PRESIDIARIO"
		set spoken "O PRESO CONVERSA COM VOCE."
		set traded "O PRESIDIARIO ACEITOU A COMIDA"
		set already "O PRESIDIARIO JA AJUDOU VOCE."
	} else {
		set tear "TEAR SHEET"; set tie "TIE STRIPES"
		set west W; set east E
		set ask "ASK FOOD OFFICER"; set throw "THROW ROPE"
		set take_food "TAKE FOOD"
		set pull "PULL ROPE"; set open "OPEN BARS KEYS"
		set take "TAKE SAW"; set leave "LEAVE SAW"
		set connect "PUT SAW OUTLET"; set power "TURN ON SAW"
		set cut "CUT DOOR SAW"
		set corridor "YOU ARE IN THE CORRIDOR."
		set thrown "THE ROPE TOUCHED SOMETHING."
		set pulled "THE KEYS CAME WITH THE ROPE!"
		set opened "THE BARS ARE OPEN!"
		set not_connected "CONNECT THE SAW FIRST."
		set connected "THE SAW IS CONNECTED."
		set powered "THE SAW IS ON."
		set cut_done "THE DOOR FELL APART."
		set label "EXITS:"
		set look LOOK
		set talk "TALK TO PRISONER"; set trade "GIVE FOOD PRISONER"
		set spoken "THE INMATE TALKS TO YOU."
		set traded "THE INMATE TOOK THE FOOD"
		set already "THE INMATE ALREADY HELPED YOU."
	}
	set ::effect_commands [dict create $look 5 $tear 9 $tie 10 $west 0 $east 0 N 0 S 0 \
		$ask 11 $take_food 3 $throw 8 $pull 10 $open 7 $take 3 $leave 4 \
		$connect 5 $cut 6 $talk 11 $trade 11]
	set result {}
	foreach spec [list \
		[list $look "" "" "" ""] \
		[list $tear "" "" "" ""] \
		[list $tie "" "" "" ""] \
		[list $west "" "" "$label $east" OFF] \
		[list $ask "" "" "" ""] \
		[list $take_food "" [expr {$::case eq "pt" ? "PEGOU." : "TAKEN."}] "" ""] \
		[list $throw "" $thrown "" ""] \
		[list $pull "" $pulled "" ""] \
		[list $open "" $opened "$label $east $west" ""] \
		[list $west "" $corridor "" ""] \
		[list N R063 "" "" ""] \
		[list N R049 "" "$label N S $east" ""] \
		[list $east R050 "" "" ""] \
		[list $east R051 "" "" ""] \
		[list $east R052 "" "" ""] \
		[list S R066 "" "" ""] \
		[list $west R066 [expr {$::case eq "pt" ? "AS GRADES IMPEDEM A PASSAGEM." : "THE BARS BLOCK YOUR WAY."}] "" ""] \
		[list $open R066 $opened "" ""] \
		[list $west R065 "" "" ""] \
		[list $west R064 "" "" ""] \
		[list $talk R064 $spoken "" ""] \
		[list $trade R064 $traded "" ""] \
		[list $trade R064 $already "" ""] \
		[list $east R065 "" "" ""] \
		[list $east R066 "" "" ""] \
		[list N R052 "" "" ""] \
		[list N R038 "" "" ""] \
		[list N R024 "" "" ""] \
		[list $take R024 "" "" ""] \
		[list S R038 "" "" ""] \
		[list S R052 "" "" ""] \
		[list $west R051 "" "" ""] \
		[list $west R050 "" "" ""] \
		[list $west R049 "" "" ""] \
		[list N R035 "" "$label S" ""] \
		[list $power R035 $not_connected "" OFF] \
		[list $connect R035 $connected "" OFF] \
		[list $power R035 $powered "" ON] \
		[list $cut R035 $cut_done "$label N S" ON] \
		[list $leave R035 "" "$label N S" OFF] \
		[list $take R024 "" "" OFF R035] \
		[list $power R035 $not_connected "" OFF] \
		[list $connect R035 $connected "" OFF] \
		[list $power R035 $powered "" ON]] {
		lappend result [effect_step $steps {*}$spec]
	}
	lappend result [list S [expr {$::case eq "pt" ? "VOCE ESTA NA SALA" : "YOU ARE IN ROOM"}] - R049 "" OFF]
	return $result
}

if {$case eq "pt"} {
	set steps {
		{N {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{S {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{L {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{O {VOCE ESTA JUNTO AS GRADES.} EMPTY}
		{N {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{S {UMA PAREDE BLOQUEIA A PASSAGEM.} EMPTY}
		{O {AS GRADES IMPEDEM A PASSAGEM.} EMPTY}
		{<LEFT> {AS GRADES IMPEDEM A PASSAGEM.} EMPTY}
		{L {VOCE ESTA EM SUA CELA.} EMPTY}
		{<BACKSPACE> {NAO DA PARA PEGAR A CAMA.} EMPTY}
		{{EXAMINE CAMA} {A CAMA E FEITA DE TIJOLOS.} EMPTY}
		{{PEGUE LENCOL} {PEGOU.} LENCOL}
		{{PEGUE LENCOL} {VOCE JA ESTA CARREGANDO.} LENCOL}
		{{SOLTE LENCOL} {DEIXOU AQUI.} EMPTY}
		{{RASGUE LENCOL} {O LENCOL VIROU TIRAS.} TIRAS}
		{{AMARRE TIRAS} {AS TIRAS VIRARAM UMA CORDA.} CORDA}
		{{SOLTE CORDA} {DEIXOU AQUI.} EMPTY}
		{OLHE {VOCE ESTA EM SUA CELA.} EMPTY}
		{{PEGUE CORDA} {PEGOU.} CORDA}
		{{SOLTE TIRAS} {VOCE NAO ESTA CARREGANDO.} CORDA}
		{{PEGUE LENCOL} {VOCE NAO VE ISSO AQUI.} CORDA}
		{XYZ {COMANDO AINDA NAO DISPONIVEL.} CORDA}
		{<FULL> {LIMITE: 30 LETRAS OU ESPACOS.} CORDA}
		{<ENTER> {COMANDO AINDA NAO DISPONIVEL.} CORDA}
		{O {VOCE ESTA JUNTO AS GRADES.} CORDA}
		{{JOGUE CORDA} {NADA ACONTECEU.} CORDA}
		{{PUXE CORDA} {NADA ACONTECEU.} CORDA}
		{{ABRA GRADES CHAVE} {VOCE NAO VE ISSO AQUI.} CORDA}
		{{PECA COMIDA GUARDA} {O GUARDA TROUXE COMIDA} CORDA}
		{{PECA COMIDA GUARDA} {O GUARDA NAO ESTA AQUI.} CORDA}
		{{PEGUE COMIDA} {PEGOU.} CORDA+COMIDA}
		{{AMARRE CORDA GRADES} {CORDA AMARRADA NAS GRADES.} CORDA+COMIDA}
		{{JOGUE CORDA} {A CORDA TOCOU EM ALGO.} CORDA+COMIDA}
		{{PUXE CORDA} {A CHAVE VEIO COM A CORDA!} CORDA+COMIDA+CHAVE}
		{{PUXE CORDA} {NADA ACONTECEU.} CORDA+COMIDA+CHAVE}
		{{SOLTE CHAVE} {DEIXOU AQUI.} CORDA+COMIDA}
		{L {VOCE ESTA EM SUA CELA.} CORDA+COMIDA}
		{{PEGUE CHAVE} {VOCE NAO VE ISSO AQUI.} CORDA+COMIDA}
		{O {VOCE ESTA JUNTO AS GRADES.} CORDA+COMIDA}
		{{PEGUE CHAVE} {PEGOU.} CORDA+COMIDA+CHAVE}
		{{ABRA GRADES CHAVE} {AS GRADES ABRIRAM!} CORDA+COMIDA+CHAVE}
		{<LEFT> {VOCE ESTA NO CORREDOR.} CORDA+COMIDA+CHAVE}
		{N {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R063}
		{S {VOCE ESTA NO CORREDOR.} CORDA+COMIDA+CHAVE}
		{S {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R091}
		{N {VOCE ESTA NO CORREDOR.} CORDA+COMIDA+CHAVE}
		{O {UMA PAREDE BLOQUEIA A PASSAGEM.} CORDA+COMIDA+CHAVE}
		{{SOLTE COMIDA} {DEIXOU AQUI.} CORDA+CHAVE}
		{L {VOCE ESTA JUNTO AS GRADES.} CORDA+CHAVE}
		{{PEGUE COMIDA} {VOCE NAO VE ISSO AQUI.} CORDA+CHAVE}
		{O {VOCE ESTA NO CORREDOR.} CORDA+CHAVE}
		{OLHE {VOCE ESTA NO CORREDOR.} CORDA+CHAVE}
		{{PEGUE COMIDA} {PEGOU.} CORDA+COMIDA+CHAVE}
		{<RIGHT> {VOCE ESTA JUNTO AS GRADES.} CORDA+COMIDA+CHAVE}
		{L {VOCE ESTA EM SUA CELA.} CORDA+COMIDA+CHAVE}
		{O {VOCE ESTA JUNTO AS GRADES.} CORDA+COMIDA+CHAVE}
		{O {VOCE ESTA NO CORREDOR.} CORDA+COMIDA+CHAVE}
		{N {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R063}
		{N {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R049}
		{L {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R050}
		{L {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R051}
		{L {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R052}
		{S {VOCE ESTA NA SALA} CORDA+COMIDA+CHAVE R066}
		{O {AS GRADES IMPEDEM A PASSAGEM.} CORDA+COMIDA+CHAVE R066}
		{{ABRA GRADES CHAVE} {AS GRADES ABRIRAM!} CORDA+COMIDA+CHAVE R066}
		{{SOLTE CHAVE} {DEIXOU AQUI.} CORDA+COMIDA R066}
		{O {VOCE ESTA NA SALA} CORDA+COMIDA R065}
		{O {VOCE ESTA NA CELA DO PRESO.} CORDA+COMIDA R064}
		{{FALE COM PRESIDIARIO} {O PRESO CONVERSA COM VOCE.} CORDA+COMIDA R064}
		{OLHE {VOCE ESTA NA CELA DO PRESO.} CORDA+COMIDA R064}
		{{PEGUE COBERTOR} {PEGOU.} CORDA+COMIDA+COBERTOR R064}
		{{SOLTE COBERTOR} {DEIXOU AQUI.} CORDA+COMIDA R064}
		{OLHE {VOCE ESTA NA CELA DO PRESO.} CORDA+COMIDA R064}
		{{PEGUE COBERTOR} {PEGOU.} CORDA+COMIDA+COBERTOR R064}
		{{DE COMIDA PRESIDIARIO} {O PRESIDIARIO ACEITOU A COMIDA} CORDA+COBERTOR+DINHEIRO R064}
		{OLHE {VOCE ESTA NA CELA DO PRESO.} CORDA+COBERTOR+DINHEIRO R064}
		{{DE COMIDA PRESIDIARIO} {O PRESIDIARIO JA AJUDOU VOCE.} CORDA+COBERTOR+DINHEIRO R064}
		{L {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO R065}
		{L {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO R066}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO R052}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO R038}
		{N {VOCE ESTA JUNTO A SERRA.} CORDA+COBERTOR+DINHEIRO R024}
		{{PEGUE SERRA} {PEGOU.} CORDA+COBERTOR+DINHEIRO+SERRA R024}
		{{SOLTE SERRA} {DEIXOU AQUI.} CORDA+COBERTOR+DINHEIRO R024}
		{{PEGUE SERRA} {PEGOU.} CORDA+COBERTOR+DINHEIRO+SERRA R024}
		{{COLOQUE SERRA TOMADA} {NAO HA TOMADA AQUI.} CORDA+COBERTOR+DINHEIRO+SERRA R024}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R038}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R052}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R051}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R050}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R049}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R063}
		{S {VOCE ESTA NO CORREDOR.} CORDA+COBERTOR+DINHEIRO+SERRA}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+DINHEIRO+SERRA R091}
		{L {UM GUARDA BLOQUEIA A PASSAGEM SUL.} CORDA+COBERTOR+DINHEIRO+SERRA R092}
		{L {ESSA SALA AINDA NAO ESTA PRONTA.} CORDA+COBERTOR+DINHEIRO+SERRA R092}
		{S {O GUARDA IMPEDE A PASSAGEM.} CORDA+COBERTOR+DINHEIRO+SERRA R092}
		{{DE DINHEIRO GUARDA} {O GUARDA DEIXOU VOCE PASSAR.} CORDA+COBERTOR+SERRA R092}
		{{DE DINHEIRO GUARDA} {VOCE JA PAGOU O GUARDA.} CORDA+COBERTOR+SERRA R092}
		{OLHE {A PASSAGEM SUL ESTA ABERTA.} CORDA+COBERTOR+SERRA R092}
		{S {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA R106}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA R105}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA R104}
		{{PEGUE LANTERNA} {PEGOU.} CORDA+COBERTOR+SERRA+LANTERNA R104}
		{{SOLTE LANTERNA} {DEIXOU AQUI.} CORDA+COBERTOR+SERRA R104}
		{{PEGUE LANTERNA} {PEGOU.} CORDA+COBERTOR+SERRA+LANTERNA R104}
		{L {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R105}
		{L {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R106}
		{N {A PASSAGEM SUL ESTA ABERTA.} CORDA+COBERTOR+SERRA+LANTERNA R092}
		{O {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R091}
		{N {VOCE ESTA NO CORREDOR.} CORDA+COBERTOR+SERRA+LANTERNA}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R063}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+SERRA+LANTERNA R049}
		{N {VOCE ESTA JUNTO A UMA PORTA TRANCADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{N {A PORTA ESTA TRANCADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{LIGUE SERRA} {COLOQUE A SERRA NA TOMADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{CORTE PORTA SERRA} {LIGUE A SERRA PRIMEIRO.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{COLOQUE SERRA TOMADA} {A SERRA ESTA NA TOMADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{LIGUE SERRA} {A SERRA ESTA LIGADA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{CORTE PORTA SERRA} {A PORTA CAIU EM PEDACOS.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{CORTE PORTA SERRA} {A PORTA JA ESTA ABERTA.} CORDA+COBERTOR+SERRA+LANTERNA R035}
		{{SOLTE SERRA} {DEIXOU AQUI.} CORDA+COBERTOR+LANTERNA R035}
		{N {VOCE ESTA NA SALA} CORDA+COBERTOR+LANTERNA R021}
		{S {A PORTA FOI CORTADA.} CORDA+COBERTOR+LANTERNA R035}
	}
} else {
	set steps {
		{N {A WALL BLOCKS THE WAY.} EMPTY}
		{S {A WALL BLOCKS THE WAY.} EMPTY}
		{E {A WALL BLOCKS THE WAY.} EMPTY}
		{W {YOU ARE BY THE BARS.} EMPTY}
		{N {A WALL BLOCKS THE WAY.} EMPTY}
		{S {A WALL BLOCKS THE WAY.} EMPTY}
		{W {THE BARS BLOCK YOUR WAY.} EMPTY}
		{<LEFT> {THE BARS BLOCK YOUR WAY.} EMPTY}
		{E {YOU ARE IN YOUR CELL.} EMPTY}
		{<BACKSPACE> {THE BED CANNOT BE MOVED.} EMPTY}
		{{EXAMINE BED} {THE BED IS MADE OF BRICKS.} EMPTY}
		{{TAKE SHEET} {TAKEN.} SHEET}
		{{TAKE SHEET} {YOU ALREADY HAVE IT.} SHEET}
		{{LEAVE SHEET} {LEFT HERE.} EMPTY}
		{{TEAR SHEET} {THE SHEET IS NOW STRIPES.} STRIPES}
		{{TIE STRIPES} {THE STRIPES BECAME A ROPE.} ROPE}
		{{LEAVE ROPE} {LEFT HERE.} EMPTY}
		{LOOK {YOU ARE IN YOUR CELL.} EMPTY}
		{{TAKE ROPE} {TAKEN.} ROPE}
		{{LEAVE STRIPES} {YOU ARE NOT CARRYING IT.} ROPE}
		{{TAKE SHEET} {YOU CANNOT SEE IT HERE.} ROPE}
		{XYZ {COMMAND NOT AVAILABLE YET.} ROPE}
		{<FULL> {LIMIT: 30 LETTERS OR SPACES.} ROPE}
		{<ENTER> {COMMAND NOT AVAILABLE YET.} ROPE}
		{W {YOU ARE BY THE BARS.} ROPE}
		{{THROW ROPE} {NOTHING HAPPENED.} ROPE}
		{{PULL ROPE} {NOTHING HAPPENED.} ROPE}
		{{OPEN BARS KEYS} {YOU CANNOT SEE IT HERE.} ROPE}
		{{ASK FOOD OFFICER} {THE OFFICER BROUGHT FOOD} ROPE}
		{{ASK FOOD OFFICER} {THE OFFICER IS NOT HERE.} ROPE}
		{{TAKE FOOD} {TAKEN.} ROPE+FOOD}
		{{TIE ROPE BARS} {THE ROPE IS TIED TO THE BARS.} ROPE+FOOD}
		{{THROW ROPE} {THE ROPE TOUCHED SOMETHING.} ROPE+FOOD}
		{{PULL ROPE} {THE KEYS CAME WITH THE ROPE!} ROPE+FOOD+KEYS}
		{{PULL ROPE} {NOTHING HAPPENED.} ROPE+FOOD+KEYS}
		{{LEAVE KEYS} {LEFT HERE.} ROPE+FOOD}
		{E {YOU ARE IN YOUR CELL.} ROPE+FOOD}
		{{TAKE KEYS} {YOU CANNOT SEE IT HERE.} ROPE+FOOD}
		{W {YOU ARE BY THE BARS.} ROPE+FOOD}
		{{TAKE KEYS} {TAKEN.} ROPE+FOOD+KEYS}
		{{OPEN BARS KEYS} {THE BARS ARE OPEN!} ROPE+FOOD+KEYS}
		{<LEFT> {YOU ARE IN THE CORRIDOR.} ROPE+FOOD+KEYS}
		{N {YOU ARE IN ROOM} ROPE+FOOD+KEYS R063}
		{S {YOU ARE IN THE CORRIDOR.} ROPE+FOOD+KEYS}
		{S {YOU ARE IN ROOM} ROPE+FOOD+KEYS R091}
		{N {YOU ARE IN THE CORRIDOR.} ROPE+FOOD+KEYS}
		{W {A WALL BLOCKS THE WAY.} ROPE+FOOD+KEYS}
		{{LEAVE FOOD} {LEFT HERE.} ROPE+KEYS}
		{E {YOU ARE BY THE BARS.} ROPE+KEYS}
		{{TAKE FOOD} {YOU CANNOT SEE IT HERE.} ROPE+KEYS}
		{W {YOU ARE IN THE CORRIDOR.} ROPE+KEYS}
		{LOOK {YOU ARE IN THE CORRIDOR.} ROPE+KEYS}
		{{TAKE FOOD} {TAKEN.} ROPE+FOOD+KEYS}
		{<RIGHT> {YOU ARE BY THE BARS.} ROPE+FOOD+KEYS}
		{E {YOU ARE IN YOUR CELL.} ROPE+FOOD+KEYS}
		{W {YOU ARE BY THE BARS.} ROPE+FOOD+KEYS}
		{W {YOU ARE IN THE CORRIDOR.} ROPE+FOOD+KEYS}
		{N {YOU ARE IN ROOM} ROPE+FOOD+KEYS R063}
		{N {YOU ARE IN ROOM} ROPE+FOOD+KEYS R049}
		{E {YOU ARE IN ROOM} ROPE+FOOD+KEYS R050}
		{E {YOU ARE IN ROOM} ROPE+FOOD+KEYS R051}
		{E {YOU ARE IN ROOM} ROPE+FOOD+KEYS R052}
		{S {YOU ARE IN ROOM} ROPE+FOOD+KEYS R066}
		{W {THE BARS BLOCK YOUR WAY.} ROPE+FOOD+KEYS R066}
		{{OPEN BARS KEYS} {THE BARS ARE OPEN!} ROPE+FOOD+KEYS R066}
		{{LEAVE KEYS} {LEFT HERE.} ROPE+FOOD R066}
		{W {YOU ARE IN ROOM} ROPE+FOOD R065}
		{W {YOU ARE IN THE INMATE'S CELL.} ROPE+FOOD R064}
		{{TALK TO PRISONER} {THE INMATE TALKS TO YOU.} ROPE+FOOD R064}
		{LOOK {YOU ARE IN THE INMATE'S CELL.} ROPE+FOOD R064}
		{{TAKE BLANKET} {TAKEN.} ROPE+FOOD+BLANKET R064}
		{{LEAVE BLANKET} {LEFT HERE.} ROPE+FOOD R064}
		{LOOK {YOU ARE IN THE INMATE'S CELL.} ROPE+FOOD R064}
		{{TAKE BLANKET} {TAKEN.} ROPE+FOOD+BLANKET R064}
		{{GIVE FOOD PRISONER} {THE INMATE TOOK THE FOOD} ROPE+BLANKET+MONEY R064}
		{LOOK {YOU ARE IN THE INMATE'S CELL.} ROPE+BLANKET+MONEY R064}
		{{GIVE FOOD PRISONER} {THE INMATE ALREADY HELPED YOU.} ROPE+BLANKET+MONEY R064}
		{E {YOU ARE IN ROOM} ROPE+BLANKET+MONEY R065}
		{E {YOU ARE IN ROOM} ROPE+BLANKET+MONEY R066}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+MONEY R052}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+MONEY R038}
		{N {YOU ARE BY THE SAW.} ROPE+BLANKET+MONEY R024}
		{{TAKE SAW} {TAKEN.} ROPE+BLANKET+MONEY+SAW R024}
		{{LEAVE SAW} {LEFT HERE.} ROPE+BLANKET+MONEY R024}
		{{TAKE SAW} {TAKEN.} ROPE+BLANKET+MONEY+SAW R024}
		{{PUT SAW OUTLET} {THERE IS NO OUTLET HERE.} ROPE+BLANKET+MONEY+SAW R024}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R038}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R052}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R051}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R050}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R049}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R063}
		{S {YOU ARE IN THE CORRIDOR.} ROPE+BLANKET+MONEY+SAW}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+MONEY+SAW R091}
		{E {A GUARD BLOCKS THE SOUTH PASSAGE.} ROPE+BLANKET+MONEY+SAW R092}
		{E {THIS ROOM IS NOT READY YET.} ROPE+BLANKET+MONEY+SAW R092}
		{S {THE GUARD BLOCKS YOUR WAY.} ROPE+BLANKET+MONEY+SAW R092}
		{{GIVE MONEY OFFICER} {THE GUARD LET YOU PASS.} ROPE+BLANKET+SAW R092}
		{{GIVE MONEY OFFICER} {YOU ALREADY PAID THE GUARD.} ROPE+BLANKET+SAW R092}
		{LOOK {THE SOUTH PASSAGE IS OPEN.} ROPE+BLANKET+SAW R092}
		{S {YOU ARE IN ROOM} ROPE+BLANKET+SAW R106}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+SAW R105}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+SAW R104}
		{{TAKE FLASHLIGHT} {TAKEN.} ROPE+BLANKET+SAW+FLASHLIGHT R104}
		{{LEAVE FLASHLIGHT} {LEFT HERE.} ROPE+BLANKET+SAW R104}
		{{TAKE FLASHLIGHT} {TAKEN.} ROPE+BLANKET+SAW+FLASHLIGHT R104}
		{E {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R105}
		{E {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R106}
		{N {THE SOUTH PASSAGE IS OPEN.} ROPE+BLANKET+SAW+FLASHLIGHT R092}
		{W {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R091}
		{N {YOU ARE IN THE CORRIDOR.} ROPE+BLANKET+SAW+FLASHLIGHT}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R063}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+SAW+FLASHLIGHT R049}
		{N {YOU ARE BY A LOCKED DOOR.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{N {THE DOOR IS LOCKED.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{TURN ON SAW} {CONNECT THE SAW FIRST.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{CUT DOOR SAW} {TURN ON THE SAW FIRST.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{PUT SAW OUTLET} {THE SAW IS CONNECTED.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{TURN ON SAW} {THE SAW IS ON.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{CUT DOOR SAW} {THE DOOR FELL APART.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{CUT DOOR SAW} {THE DOOR IS ALREADY OPEN.} ROPE+BLANKET+SAW+FLASHLIGHT R035}
		{{LEAVE SAW} {LEFT HERE.} ROPE+BLANKET+FLASHLIGHT R035}
		{N {YOU ARE IN ROOM} ROPE+BLANKET+FLASHLIGHT R021}
		{S {THE DOOR IS CUT OPEN.} ROPE+BLANKET+FLASHLIGHT R035}
	}
}

after time 5 {type_via_keybuf "\r"}
after time 30 {
	if {$::case eq "en"} {press 8 0x80}
	after time 2 {press 7 0x80}
}
after time 36 {press 7 0x80}
after time [expr {[info exists ::env(ALCATRAZ_EFFECTS_TEST)] ? 1200 : 600}] {fail "tempo limite"}
set ::opening_psg_seen 0
set ::opening_fm_seen 0
set ::opening_audio_probes 0
after time 55 probe_opening_audio
