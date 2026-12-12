# Core library link-line guard (Phase 0 dependency law).
#
# qte_engine is a base library: it may depend on Qt Widgets only. It must never
# link QFluentRibbon or MultiProcessShell. Integration belongs in the examples,
# the MPS demos, or Volition.
#
# The check reads the actual target_link_libraries() arguments through the
# LINK_LIBRARIES / INTERFACE_LINK_LIBRARIES target properties, so comments in
# CMake sources can never satisfy or fool it (a commented-out
# QThemeEngine::engine line is not an argument and is not seen here).
#
# Failure is a configure-time FATAL_ERROR: the build never reaches the linker
# with a violated dependency law.

function(qte_assert_core_link_isolated target)
	if(NOT TARGET ${target})
		message(WARNING "qte_assert_core_link_isolated: target '${target}' does not exist; check skipped")
		return()
	endif()
	set(_qte_forbidden
		"QFluentRibbon"
		"qfr_ribbon"
		"MultiProcessShell"
		"mps_host"
		"mps_client"
		"mps_ipc"
		"mps::"
	)
	foreach(_prop LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
		get_target_property(_qte_items ${target} ${_prop})
		if(NOT _qte_items)
			continue()
		endif()
		foreach(_qte_item IN LISTS _qte_items)
			foreach(_qte_bad IN LISTS _qte_forbidden)
				if(_qte_item MATCHES "${_qte_bad}")
					message(FATAL_ERROR
						"Dependency law violation: core target '${target}' links '${_qte_item}' (found in ${_prop}).\n"
						"qte_engine must not link QFluentRibbon or MultiProcessShell.\n"
						"Move the integration into examples/, MPS demos/, or Volition instead."
					)
				endif()
			endforeach()
		endforeach()
	endforeach()
endfunction()
