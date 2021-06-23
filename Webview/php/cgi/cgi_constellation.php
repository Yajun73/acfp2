<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "btn_fcr_capture_show":
			$ret = ppython("constellation::btn_fcr_capture_show");
			echo $ret;
		  	break;

		case "btn_adc_capture_show":
			$ret = ppython("constellation::btn_adc_capture_show");
			echo $ret;
		  	break;

		case "btn_empty_cache":
			// $ret = ppython("constellation::btn_empty_cache");
			system("empty.bat");
			echo "empty cache ok.";
		  	break;

		
		default:
			echo "null";
	}

?>