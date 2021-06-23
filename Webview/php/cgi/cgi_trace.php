<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "btn_get_freq":
			$ret = ppython("trace::btn_get_freq");
			echo $ret;
		  	break;

		case "btn_set_freq":
			$freq_set_p1 	= $_GET['freq_set_p1'];
			$ret = ppython("trace::btn_set_freq", $freq_set_p1);
			echo $ret;
		  	break;

		case "btn_get_charts":
			$ret = ppython("trace::btn_get_charts");
			echo $ret;
		  	break;

		
		default:
			echo "null";
	}

?>